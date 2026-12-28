// SPDX-License-Identifier: GPL-3.0-or-later
#include "core.h"
#include "keys.h"
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <fcitx/userinterface.h>
#include <fcitx/candidatelist.h>
#include <fcitx-utils/eventdispatcher.h>
#include <atomic>
#include <map>

namespace {
using namespace fcitx;
using namespace meltype;

bool sensitive(InputContext *ic) {
    auto flags = ic->capabilityFlags();
    return flags.test(CapabilityFlag::Password) || flags.test(CapabilityFlag::Sensitive);
}

using Bridge = EngineSink<EventDispatcher, Host>;

class Candidate final : public CandidateWord {
    std::weak_ptr<Bridge> bridge;
    uint64_t generation, revision;
    int index;
public:
    Candidate(std::string label, const std::shared_ptr<Bridge> &b, uint64_t g, uint64_t r, int i)
        : CandidateWord(Text(std::move(label))), bridge(b), generation(g), revision(r), index(i) {}
    void select(InputContext *ic) const override {
        // deliver may replace the panel and destroy this word.
        if (auto b = bridge.lock(); ic && b && b->deliver)
            b->deliver(ic, generation, revision, index);
    }
};

Json fieldFor(InputContext *ic, bool composing) {
    auto flags = ic->capabilityFlags();
    auto traits = Json::array();
    if (flags.test(CapabilityFlag::Password)) traits.push_back("Password");
    if (flags.test(CapabilityFlag::Sensitive)) traits.push_back("Private");
    if (flags.test(CapabilityFlag::Terminal)) traits.push_back("Terminal");
    return {{"traits", traits}, {"composing", composing}, {"showTypingCandidates", !sensitive(ic)}};
}

struct Held {
    int vk;
    bool consumed;
    bool sent;
};

struct State final : InputContextProperty {
    inline static std::atomic<uint64_t> next{};
    const std::string id = std::to_string(++next);
    std::shared_ptr<Bridge> bridge;
    uint64_t generation = ++next, revision = 0;
    bool failed = false;
    bool active = false;
    bool composing = false;
    bool japanese = true;
    std::map<uint32_t, Held> held;

    explicit State(std::shared_ptr<Bridge> b) : bridge(std::move(b)) {}
    ~State() override { discard(nullptr); }

    void display(InputContext *ic, const View &view) {
        auto &panel = ic->inputPanel();
        Text text;
        composing = !view.text.empty();
        if (composing) {
            view.format([&](const auto &part, auto flags) { text.append(part, flags); });
            text.setCursor(cursor(text.toString(), view.back).offset);
        }
        bool client = ic->capabilityFlags().test(CapabilityFlag::Preedit);
        panel.setClientPreedit(client ? text : Text());
        panel.setPreedit(client ? Text() : text);
        ++revision;
        if (composing && !view.items.empty()) {
            auto list = std::make_unique<CommonCandidateList>();
            list->setPageSize(9);
            list->setLabels(std::vector<std::string>(9, ""));
            list->setCursorPositionAfterPaging(CursorPositionAfterPaging::DonotChange);
            for (size_t i = 0; i < view.items.size(); ++i) {
                auto label = view.items[i];
                if (i < view.notes.size() && !view.notes[i].empty()) label += "　" + view.notes[i];
                list->append<Candidate>(std::move(label), bridge, generation, revision, static_cast<int>(i));
            }
            if (view.selected >= 0 && view.selected < static_cast<int>(view.items.size())) {
                list->setPage(view.selected / 9);
                list->setGlobalCursorIndex(view.selected);
            }
            panel.setCandidateList(std::move(list));
        } else {
            panel.setCandidateList(nullptr);
        }
        ic->updatePreedit();
        ic->updateUserInterface(UserInterfaceComponent::InputPanel);
    }

    void discard(InputContext *ic) noexcept {
        auto previous = generation;
        bridge->current.compare_exchange_strong(previous, 0);
        generation = ++next;
        held.clear();
        japanese = true;
        try {
            if (bridge->host) bridge->host->send(id, "InstanceDestroyed", ic ? fieldFor(ic, composing) : Json::object());
        } catch (...) {
            failed = true;
        }
        if (ic && composing) display(ic, {});
    }

    bool apply(InputContext *ic, const Reply &reply) {
        japanese = reply.japanese;
        for (const auto &edit : reply.commits) {
            if (!edit.text.empty()) ic->commitString(edit.text);
            for (int n = cursor(edit.text, edit.back).left; n > 0; --n) {
                ic->forwardKey(Key(FcitxKey_Left), false);
                ic->forwardKey(Key(FcitxKey_Left), true);
            }
        }
        display(ic, reply.view);
        return reply.consumed;
    }

    void process(InputContext *ic, KeyEvent &event) {
        auto &host = bridge->host;
        if (!active || failed || !host || !ic->hasFocus()) return;
        if (sensitive(ic)) {
            discard(ic);
            return;
        }
        bridge->current = generation;
        auto raw = event.rawKey();
        uint32_t code = raw.code() > 8 ? raw.code() - 8 : 0;
        Json physical{{"type", "Evdev"}, {"code", code}};
        auto field = fieldFor(ic, composing);
        if (event.isRelease()) {
            auto node = held.extract(code);
            if (node.empty()) return;
            auto press = node.mapped();
            if (press.sent) {
                apply(ic, host->send(id, "KeyReleased", field,
                                     {{"vk", press.vk}, {"interrupted", false}, {"physical", physical}}));
            }
            if (press.consumed) event.filterAndAccept();
            return;
        }
        auto [vk, ch] = virtualKey(event.key().sym());
        if (!vk && !ch) return;
        auto mods = event.key().states();
        bool shift = mods.test(KeyState::Shift), ctrl = mods.test(KeyState::Ctrl);
        bool alt = mods.test(KeyState::Alt), command = mods.test(KeyState::Super);
        bool plain = !shift && !ctrl && !alt && !command;
        bool repeat = raw.states().test(KeyState::Repeat);
        bool consumed = true, sent = false;
        if (plain && vk == 0x19) {
            if (!repeat) apply(ic, host->send(id, "ModeToggleRequested", field));
        } else {
            if (!japanese && ch && !composing) return;
            Json key{{"vk", vk}, {"ch", ch}, {"shift", shift}, {"ctrl", ctrl},
                     {"alt", alt}, {"command", command}, {"repeat", repeat},
                     {"capsLock", raw.states().test(KeyState::CapsLock)}};
            if (code) key["physical"] = physical;
            consumed = apply(ic, host->send(id, "KeyPressed", field, key));
            sent = true;
        }
        if (code) held[code] = {vk, consumed, sent};
        if (consumed) event.filterAndAccept();
    }
};

class Meltype final : public InputMethodEngineV2 {
    std::shared_ptr<Bridge> bridge = std::make_shared<Bridge>();
    FactoryFor<State> factory;
    bool ready = false;
    std::unique_ptr<HandlerTableEntry<EventHandler>> watcher, focus;

    State *state(InputContext *ic) { return ready ? ic->propertyFor(&factory) : nullptr; }

public:
    explicit Meltype(Instance *instance)
        : factory([b = bridge](InputContext &) { return new State(b); }) {
        try {
            bridge->dispatcher.attach(&instance->eventLoop());
            bridge->host = std::make_unique<Host>(&Bridge::notify);
            require(instance->inputContextManager().registerProperty("meltypeP2", &factory));
            watcher = instance->watchEvent(EventType::InputContextCapabilityChanged,
                EventWatcherPhase::PreInputMethod, [this](Event &event) {
                    auto *ic = static_cast<InputContextEvent &>(event).inputContext();
                    if (auto *s = state(ic); s && s->active && sensitive(ic)) s->discard(ic);
                });
            focus = instance->watchEvent(EventType::InputContextFocusOut,
                EventWatcherPhase::PreInputMethod, [this](Event &event) {
                    auto *ic = static_cast<InputContextEvent &>(event).inputContext();
                    if (auto *s = state(ic); s && s->active) s->discard(ic);
                });
            bridge->deliver = [this, instance](InputContext *source, uint64_t generation,
                                               uint64_t revision, int index) {
                auto *ic = instance->mostRecentInputContext();
                if (!ic || (source && source != ic) || !ic->hasFocus() || sensitive(ic) ||
                    instance->inputMethod(ic) != "meltype" || instance->inputMethodEngine(ic) != this ||
                    generation != bridge->current.load()) return;
                auto *s = state(ic);
                if (!s || !s->active || s->failed || !s->composing || s->generation != generation ||
                    (source && s->revision != revision)) return;
                try {
                    auto type = source ? "CandidateClicked" : "ConversionFinished";
                    s->apply(ic, bridge->host->send(s->id, type, fieldFor(ic, true), nullptr, index));
                } catch (...) {
                    s->discard(ic);
                    s->failed = true;
                }
            };
            Bridge::activate(bridge);
            ready = true;
        } catch (...) {
            bridge->stop();
            __android_log_write(ANDROID_LOG_ERROR, "Meltype", "Core initialization failed");
        }
    }

    ~Meltype() override {
        ready = false;
        if (bridge->host) bridge->stop();
    }

    void activate(const InputMethodEntry &, InputContextEvent &event) override {
        auto *ic = event.inputContext();
        if (auto *s = state(ic)) {
            s->discard(ic);
            s->active = true;
        }
    }

    void deactivate(const InputMethodEntry &, InputContextEvent &event) override {
        auto *ic = event.inputContext();
        if (auto *s = state(ic)) {
            s->active = false;
            s->discard(ic);
        }
    }

    void reset(const InputMethodEntry &, InputContextEvent &event) override {
        auto *ic = event.inputContext();
        if (auto *s = state(ic)) s->discard(ic);
    }

    void keyEvent(const InputMethodEntry &, KeyEvent &event) override {
        auto *ic = event.inputContext();
        if (auto *s = state(ic)) {
            try {
                s->process(ic, event);
            } catch (...) {
                s->discard(ic);
                s->failed = true;
                __android_log_write(ANDROID_LOG_ERROR, "Meltype", "Core request failed");
            }
        }
    }
};

class MeltypeFactory final : public AddonFactory {
public:
    AddonInstance *create(AddonManager *manager) override {
        return new Meltype(manager->instance());
    }
};
} // namespace

FCITX_ADDON_FACTORY(MeltypeFactory)

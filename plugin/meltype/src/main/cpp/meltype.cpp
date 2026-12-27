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
#include <atomic>
#include <map>

namespace {
using namespace fcitx;
using namespace meltype;

Json fieldFor(InputContext *ic, bool composing) {
    auto flags = ic->capabilityFlags();
    auto traits = Json::array();
    if (flags.test(CapabilityFlag::Password)) traits.push_back("Password");
    if (flags.test(CapabilityFlag::Sensitive)) traits.push_back("Private");
    if (flags.test(CapabilityFlag::Terminal)) traits.push_back("Terminal");
    return {{"traits", traits}, {"composing", composing}};
}

struct Held {
    int vk;
    bool consumed;
    bool sent;
};

struct State final : InputContextProperty {
    inline static std::atomic<uint64_t> next{};
    const std::string id = std::to_string(++next);
    std::shared_ptr<Host> host;
    bool active = false;
    bool composing = false;
    bool japanese = true;
    std::map<uint32_t, Held> held;

    explicit State(std::shared_ptr<Host> h) : host(std::move(h)) {}
    ~State() override { discard(nullptr); }

    void display(InputContext *ic, const Edit &view) {
        auto &panel = ic->inputPanel();
        Text text;
        composing = !view.text.empty();
        if (composing) {
            text.append(view.text, TextFormatFlag::Underline);
            text.setCursor(cursor(view.text, view.back).offset);
        }
        bool client = ic->capabilityFlags().test(CapabilityFlag::Preedit);
        panel.setClientPreedit(client ? text : Text());
        panel.setPreedit(client ? Text() : text);
        ic->updatePreedit();
        ic->updateUserInterface(UserInterfaceComponent::InputPanel);
    }

    void discard(InputContext *ic) noexcept {
        held.clear();
        japanese = true;
        try {
            if (host) host->send(id, "InstanceDestroyed", ic ? fieldFor(ic, composing) : Json::object());
        } catch (...) {
            host.reset();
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
        if (!active || !host) return;
        if (ic->capabilityFlags().test(CapabilityFlag::Password)) {
            discard(ic);
            return;
        }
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
        } else if (plain && (vk == 0x20 || vk == 0x1c)) {
            if (!composing) return;
            apply(ic, host->send(id, "CommitRequested", field));
            if (vk == 0x20) ic->commitString(" ");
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
    FactoryFor<State> factory;
    bool ready = false;
    std::unique_ptr<HandlerTableEntry<EventHandler>> watcher;

    State *state(InputContext *ic) { return ready ? ic->propertyFor(&factory) : nullptr; }

public:
    Meltype(Instance *instance, std::shared_ptr<Host> host)
        : factory([host](InputContext &) { return new State(host); }) {
        if (!host) return;
        ready = instance->inputContextManager().registerProperty("meltypeP1", &factory);
        if (!ready) return;
        watcher = instance->watchEvent(EventType::InputContextCapabilityChanged,
            EventWatcherPhase::PreInputMethod, [this](Event &event) {
                auto *ic = static_cast<InputContextEvent &>(event).inputContext();
                if (auto *s = state(ic); s && s->active &&
                    ic->capabilityFlags().test(CapabilityFlag::Password)) s->discard(ic);
            });
        __android_log_write(ANDROID_LOG_INFO, "Meltype", "Core protocol v1 ready");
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
                s->host.reset();
                __android_log_write(ANDROID_LOG_ERROR, "Meltype", "Core request failed");
            }
        }
    }
};

class MeltypeFactory final : public AddonFactory {
public:
    AddonInstance *create(AddonManager *manager) override {
        std::shared_ptr<Host> host;
        try {
            static const Library library;
            host = std::make_shared<Host>(library);
        } catch (...) {
            __android_log_write(ANDROID_LOG_ERROR, "Meltype", "Core initialization failed");
        }
        return new Meltype(manager->instance(), host);
    }
};
} // namespace

FCITX_ADDON_FACTORY(MeltypeFactory)

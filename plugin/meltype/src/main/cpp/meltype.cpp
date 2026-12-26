// SPDX-License-Identifier: LGPL-2.1-or-later
#include <android/log.h>
#include <dlfcn.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/instance.h>
#include <memory>
#include <mutex>
#include <string>

namespace {
using Callback = void (*)(const char *, void *);
using Sync = int32_t (*)(char *, int32_t);
using Start = int32_t (*)(Callback, void *);

void report(fcitx::InputContext *ic, const std::string &result) {
    auto text = "[Meltype P0-b " + result + "]";
    __android_log_write(ANDROID_LOG_INFO, "Meltype", text.c_str());
    ic->commitString(text);
}

struct Library {
    Sync sync{};
    Start start{};
    std::string error;

    void fail(const char *stage) {
        auto reason = dlerror();
        error = std::string(stage) + ": " + (reason ? reason : "unknown");
    }

    Library() {
        Dl_info info{};
        if (!dladdr(reinterpret_cast<void *>(&report), &info) || !info.dli_fname) {
            error = "dladdr: no filename";
            return;
        }
        std::string path(info.dli_fname);
        auto slash = path.rfind('/');
        if (slash == std::string::npos) {
            error = "dladdr: no directory";
            return;
        }
        // Keep both the callback code and NativeAOT resident for process life.
        if (!dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL)) { fail("pin"); return; }
        path.replace(slash + 1, std::string::npos, "libmeltype_p0b.so");
        __android_log_print(ANDROID_LOG_INFO, "Meltype", "dlopen %s", path.c_str());
        void *handle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) { fail("dlopen"); return; }
        sync = reinterpret_cast<Sync>(dlsym(handle, "meltype_p0b_sync_probe"));
        if (!sync) { fail("dlsym sync"); return; }
        start = reinterpret_cast<Start>(dlsym(handle, "meltype_p0b_async_probe"));
        if (!start) fail("dlsym async");
    }
};

struct Gate {
    std::mutex mutex;
    fcitx::EventDispatcher *dispatcher{};
};

struct Request {
    std::shared_ptr<Gate> gate;
    fcitx::TrackableObjectReference<fcitx::InputContext> context;
    std::weak_ptr<int> activation;
    std::string version;
};

void complete(const char *message, void *data) noexcept {
    std::unique_ptr<Request> request(static_cast<Request *>(data));
    try {
        auto gate = request->gate;
        std::lock_guard lock(gate->mutex);
        if (!gate->dispatcher) return;
        // Copy the pinned UTF-8 bytes before returning to the managed worker.
        gate->dispatcher->schedule([r = *request, msg = std::string(message)] {
            if (r.activation.expired()) return;
            auto *ic = r.context.get();
            if (!ic || !ic->hasFocus()) return;
            report(ic, msg == "OK" ? "OK: " + r.version + " | dlopen=OK | async=OK"
                                   : "ERR: async: " + msg);
        });
    } catch (...) {
        __android_log_write(ANDROID_LOG_ERROR, "Meltype", "dispatch failed");
    }
}

class Meltype final : public fcitx::InputMethodEngineV2 {
    std::shared_ptr<Gate> gate = std::make_shared<Gate>();
    std::shared_ptr<int> activation;
    fcitx::TrackableObjectReference<fcitx::InputContext> current;
    std::string keys;
    const Library &lib;

public:
    Meltype(fcitx::Instance *instance, const Library &library) : lib(library) {
        gate->dispatcher = &instance->eventDispatcher();
    }

    ~Meltype() override {
        std::lock_guard lock(gate->mutex);
        gate->dispatcher = nullptr;
    }

    void activate(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &event) override {
        current = event.inputContext()->watch();
        activation = std::make_shared<int>();
        keys.clear();
    }

    void deactivate(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &event) override {
        if (current.get() == event.inputContext()) activation.reset();
    }

    void keyEvent(const fcitx::InputMethodEntry &, fcitx::KeyEvent &event) override {
        auto *ic = event.inputContext();
        if (event.isRelease() || !activation || current.get() != ic) return;
        auto sym = event.key().sym();
        if (sym >= FcitxKey_a && sym <= FcitxKey_z &&
            !event.key().states().test(fcitx::KeyState::Ctrl) &&
            !event.key().states().test(fcitx::KeyState::Alt) &&
            !event.key().states().test(fcitx::KeyState::Super)) {
            keys += static_cast<char>(sym);
            if (keys.size() > 5) keys.erase(0, 1);
        } else {
            keys.clear();
        }
        // Never filter or accept the original event.
        if (sym != FcitxKey_question && keys != "probe") return;
        keys.clear();
        if (!lib.error.empty()) return report(ic, "ERR: " + lib.error);
        char version[128]{};
        auto rc = lib.sync(version, sizeof(version));
        if (rc || !std::string(version).starts_with(".NET 11."))
            return report(ic, "ERR: sync: " + std::to_string(rc) + " " + version);
        auto *request = new Request{gate, current, activation, version};
        if (auto status = lib.start(complete, request)) {
            delete request;
            report(ic, "ERR: start: " + std::to_string(status));
        }
    }
};

class MeltypeFactory final : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        // Resolve and pin libraries once, before handling any input.
        static const Library library;
        return new Meltype(manager->instance(), library);
    }
};
} // namespace

FCITX_ADDON_FACTORY(MeltypeFactory)

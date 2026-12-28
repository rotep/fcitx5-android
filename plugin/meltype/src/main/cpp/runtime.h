// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <stdexcept>

namespace fcitx { class InputContext; }

namespace meltype {
// NativeAOT shutdown is irreversible. Never retry a partially initialized
// runtime or destroy it while process-wide worker callbacks can still run.
template<class Library>
Library &processLibrary(void (*notify)()) {
    static std::mutex gate;
    static Library *library = nullptr;
    static bool attempted = false;
    std::lock_guard lock(gate);
    if (!attempted) {
        attempted = true;
        auto instance = std::make_unique<Library>();
        instance->start(notify);
        library = instance.release();
    }
    if (!library) throw std::runtime_error("Core initialization failed");
    return *library;
}

template<class Dispatcher, class Host>
struct EngineSink {
    Dispatcher dispatcher;
    std::atomic<uint64_t> current{};
    std::function<void(fcitx::InputContext *, uint64_t, uint64_t, int)> deliver;
    std::unique_ptr<Host> host;

    static void activate(const std::shared_ptr<EngineSink> &sink) {
        auto &route = routing();
        std::lock_guard lock(route.gate);
        route.target = sink;
    }

    static void notify() noexcept {
        try {
            auto &route = routing();
            // Hold the lock through schedule so detach cannot race it.
            std::lock_guard lock(route.gate);
            auto sink = route.target.lock();
            if (!sink) return;
            auto generation = sink->current.load();
            if (!generation) return;
            sink->dispatcher.schedule([weak = route.target, generation] {
                if (auto s = weak.lock(); s && s->current == generation && s->deliver)
                    s->deliver(nullptr, generation, 0, -1);
            });
        } catch (...) {} // No exceptions across the C ABI.
    }

    void stop() {
        {
            auto &route = routing();
            std::lock_guard lock(route.gate);
            if (route.target.lock().get() == this) route.target.reset();
            ++current;
        }
        // Only the event loop touches deliver and host. Never hold the
        // routing lock when calling back into NativeAOT.
        deliver = {};
        host.reset();
        dispatcher.detach();
    }

private:
    struct Route {
        std::mutex gate;
        std::weak_ptr<EngineSink> target;
    };

    static Route &routing() {
        static auto *route = new Route;
        return *route;
    }
};
} // namespace meltype

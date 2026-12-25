// SPDX-License-Identifier: LGPL-2.1-or-later
#include <android/log.h>
#include <fcitx/addonfactory.h>
#include <fcitx/inputmethodengine.h>

namespace {
class Meltype final : public fcitx::InputMethodEngineV2 {
public:
    void activate(const fcitx::InputMethodEntry &, fcitx::InputContextEvent &) override {
        __android_log_write(ANDROID_LOG_INFO, "Meltype", "P0-a activated");
    }

    void keyEvent(const fcitx::InputMethodEntry &, fcitx::KeyEvent &) override {
        // Leave the event unfiltered and unaccepted for the frontend.
    }
};

class MeltypeFactory final : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance *create(fcitx::AddonManager *) override {
        __android_log_write(ANDROID_LOG_INFO, "Meltype", "P0-a initialized");
        return new Meltype;
    }
};
} // namespace

FCITX_ADDON_FACTORY(MeltypeFactory)

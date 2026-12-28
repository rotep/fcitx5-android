// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "protocol.h"
#include "runtime.h"
#include "mozc_bridge.h"
#include <chrono>
#include <android/log.h>
#include <dlfcn.h>
#include <fcitx-utils/standardpath.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <linux/fs.h>
#include <cstdlib>
#include <filesystem>
#include <memory>

namespace meltype {
namespace fs = std::filesystem;

inline void require(bool ok) {
    if (!ok) throw std::runtime_error("Core unavailable");
}

inline void seedConfig(const fs::path &data) {
    const auto config = data / "config.json";
    if (fs::exists(config)) return;
    constexpr char initial[] = R"({"SettingsVersion":20,"AutoDetection":true,"EnglishFirstInput":false,"LiveConversion":true,"PredictiveCandidates":true,"LearningEnabled":false,"UseZenzai":false,"FileLog":false})";
    auto temp = (data / ".config-XXXXXX").string();
    int fd = mkstemp(temp.data());
    require(fd >= 0);
    bool ok = write(fd, initial, sizeof(initial)-1) == sizeof(initial)-1 && fsync(fd) == 0;
    if (close(fd)) ok = false;
    // Android emulated external storage does not support hard links.
    if (ok && syscall(SYS_renameat2, AT_FDCWD, temp.c_str(), AT_FDCWD,
                      config.c_str(), RENAME_NOREPLACE) != 0) {
        const int error = errno;
        ok = error == EEXIST;
        if (error == ENOSYS || error == EINVAL || error == EOPNOTSUPP) {
            // Serialize fallback seeders. lstat also protects dangling symlinks.
            // Unrelated editors need to respect the lock to avoid a rename race.
            int lock = open((data / ".config.lock").c_str(),
                            O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
            if (lock >= 0) {
                if (flock(lock, LOCK_EX) == 0) {
                    struct stat st{};
                    ok = lstat(config.c_str(), &st) == 0 ||
                         (errno == ENOENT && rename(temp.c_str(), config.c_str()) == 0);
                }
                close(lock);
            }
        }
    }
    unlink(temp.c_str());
    require(ok);
}

template<class F>
F symbol(void *lib, const char *name) {
    auto fn = reinterpret_cast<F>(dlsym(lib, name));
    require(fn != nullptr);
    return fn;
}

struct Library {
    using Free = void (*)(char *);
    using Owned = std::unique_ptr<char, Free>;
    Free release;
    void *(*create)();
    void (*destroy)(void *);
    char *(*handle)(void *, const char *);

    static inline decltype(&meltype_mozc_request) convert = nullptr;
    static char *requestMozc(const char *line) { return convert(line); }

    void start(void (*notify)()) {
        using Path = fcitx::StandardPath;
        const auto &paths = Path::global();
        fs::path base = paths.userDirectory(Path::Type::PkgData);
        fs::path dict = paths.locate(Path::Type::PkgData, "meltype/mozc.data");
        require(base.is_absolute() && dict.is_absolute() && fs::is_regular_file(dict)
                && access(dict.c_str(), R_OK) == 0);
        auto data = base / "meltype/p2";
        auto profile = data / "mozc-profile";
        fs::create_directories(data);
        require(!fs::is_symlink(data) && !fs::is_symlink(profile));
        fs::create_directory(profile);
        // Only Mozc's disposable profile is reset. Never touch user configuration.
        for (const auto &entry : fs::directory_iterator(profile))
            fs::remove_all(entry.path());
        seedConfig(data);
        require(setenv("MELTYPE_DATA_DIR", data.c_str(), 1) == 0);

        Dl_info info{};
        require(dladdr(reinterpret_cast<void *>(&seedConfig), &info) && info.dli_fname);
        auto dir = fs::path(info.dli_fname).parent_path();
        require(!dir.empty());
        // Worker callbacks also execute code in this addon after Fcitx unloads it.
        require(dlopen(info.dli_fname, RTLD_NOW | RTLD_LOCAL) != nullptr);
        auto lib = dlopen((dir / "libMeltypeNative.so").c_str(), RTLD_NOW | RTLD_LOCAL);
        require(lib != nullptr);
        auto mozc = dlopen((dir / "libmeltype_mozc.so").c_str(), RTLD_NOW | RTLD_LOCAL);
        require(mozc != nullptr);
        release = symbol<Free>(lib, "meltype_free");
        create = symbol<decltype(create)>(lib, "meltype_ime_create");
        destroy = symbol<decltype(destroy)>(lib, "meltype_ime_destroy");
        handle = symbol<decltype(handle)>(lib, "meltype_ime_handle");
        auto directory = symbol<char *(*)()>(lib, "meltype_data_directory");
        auto version = symbol<char *(*)()>(lib, "meltype_version");
        auto init = symbol<int (*)(decltype(&meltype_mozc_request))>(lib, "meltype_android_init");
        auto setReady = symbol<void (*)(void (*)())>(lib, "meltype_set_conversion_ready");
        auto startMozc = symbol<decltype(&meltype_mozc_init)>(mozc, "meltype_mozc_init");
        convert = symbol<decltype(&meltype_mozc_request)>(mozc, "meltype_mozc_request");
        Owned actual(directory(), release);
        require(actual && data.string() == actual.get());
        char ver[128]{};
        require(startMozc(dict.c_str(), profile.c_str(), ver, sizeof(ver)) == 1);
        require(ver[0] && std::string_view(ver) != "0.0.0");
        require(init(&requestMozc) == 1);
        setReady(notify);
        Owned core(version(), release);
        require(core && *core);
        versions = std::string("Core ") + core.get() + " Mozc " + ver;
    }
    std::string versions;
};

class Host {
    using Clock = std::chrono::steady_clock;
    Library &lib;
    std::unique_ptr<void, void (*)(void *)> host{nullptr, nullptr};

public:
    explicit Host(void (*notify)(), Clock::time_point begin = Clock::now())
        : lib(processLibrary<Library>(notify)) {
        host = {lib.create(), lib.destroy};
        require(host != nullptr);
        send("startup", "StateRequested");
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - begin);
        __android_log_print(ANDROID_LOG_INFO, "Meltype", "%s initialized in %lld ms",
                            lib.versions.c_str(), static_cast<long long>(elapsed.count()));
    }

    Reply send(const std::string &id, const char *type, Json field = Json::object(),
               Json key = nullptr, int index = -1) const {
        auto body = request(id, type, std::move(field), std::move(key), index).dump();
        Library::Owned raw(lib.handle(host.get(), body.c_str()), lib.release);
        return decode(raw.get());
    }
};
} // namespace meltype

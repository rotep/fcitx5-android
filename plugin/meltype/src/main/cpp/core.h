// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "protocol.h"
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
    constexpr char initial[] = R"({"SettingsVersion":20,"AutoDetection":false,"EnglishFirstInput":false,"LiveConversion":false,"PredictiveCandidates":false,"LearningEnabled":false,"UseZenzai":false,"FileLog":false})";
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

    Library() {
        using Path = fcitx::StandardPath;
        fs::path base = Path::global().userDirectory(Path::Type::PkgData);
        require(base.is_absolute());
        auto data = base / "meltype/p1";
        auto app = base / "meltype/p1-app";
        fs::create_directories(data);
        fs::create_directories(app);
        require(fs::is_directory(app) && fs::is_empty(app));
        seedConfig(data);
        require(setenv("MELTYPE_DATA_DIR", data.c_str(), 1) == 0);

        Dl_info info{};
        require(dladdr(reinterpret_cast<void *>(&seedConfig), &info) && info.dli_fname);
        auto dir = fs::path(info.dli_fname).parent_path();
        require(!dir.empty());
        // NativeAOT cannot be unloaded. Retain the dlopen reference for process life.
        auto lib = dlopen((dir / "libMeltypeNative.so").c_str(), RTLD_NOW | RTLD_LOCAL);
        require(lib != nullptr);
        release = symbol<Free>(lib, "meltype_free");
        create = symbol<decltype(create)>(lib, "meltype_ime_create");
        destroy = symbol<decltype(destroy)>(lib, "meltype_ime_destroy");
        handle = symbol<decltype(handle)>(lib, "meltype_ime_handle");
        auto directory = symbol<char *(*)()>(lib, "meltype_data_directory");
        auto init = symbol<int (*)(const char *)>(lib, "meltype_init");
        Owned actual(directory(), release);
        require(actual && data.string() == actual.get());
        // StartConverter returns MozcInstalled (false for P1). Validate via create + StateRequested.
        init(app.c_str());
    }
};

class Host {
    const Library &lib;
    std::unique_ptr<void, void (*)(void *)> host;

public:
    explicit Host(const Library &api) : lib(api), host(api.create(), api.destroy) {
        require(host != nullptr);
        send("startup", "StateRequested");
    }

    Reply send(const std::string &id, const char *type, Json field = Json::object(),
               Json key = nullptr) const {
        Json event{{"version", 1}, {"type", type}, {"instance", id}, {"field", std::move(field)}};
        if (!key.is_null()) event["key"] = std::move(key);
        auto request = event.dump();
        Library::Owned raw(lib.handle(host.get(), request.c_str()), lib.release);
        return decode(raw.get());
    }
};
} // namespace meltype

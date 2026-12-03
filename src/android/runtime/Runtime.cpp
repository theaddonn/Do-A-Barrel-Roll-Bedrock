#include "Runtime.hpp"
#include "Input.hpp"
#include "Log.hpp"
#include "config/Settings.hpp"
#include "game/Hooks.hpp"
#include "game/Camera.hpp"
#include "ui/Hud.hpp"
#include "ui/Feedback.hpp"
#include <android/dlext.h>
#include <dlfcn.h>

namespace dabr {
namespace {
void* (*openNext)(const char*, int){};
void* (*openExtNext)(const char*, int, const android_dlextinfo*){};
thread_local bool insideLoader{};
void notifyLoad(const char* name) {
    if (insideLoader || !name) return;
    insideLoader = true;
    Runtime::get().libraryLoaded(name);
    insideLoader = false;
}
void* openHook(const char* name, int flags) {
    auto* handle = openNext(name, flags);
    if (handle) notifyLoad(name);
    return handle;
}
void* openExtHook(const char* name, int flags, const android_dlextinfo* info) {
    auto* handle = openExtNext(name, flags, info);
    if (handle) notifyLoad(name);
    return handle;
}
}
Runtime& Runtime::get() { static Runtime runtime; return runtime; }
bool Runtime::active() const { return running.load(std::memory_order_acquire) && wanted.load(std::memory_order_acquire); }
const Targets& Runtime::native() const { return targets; }
Menu& Runtime::modMenu() { return menu; }
bool Runtime::hudTop() const {
    return hudFlag && hudFlag(nullptr, nullptr) && !(menuFlag && menuFlag(nullptr, nullptr)) && !(pauseFlag && pauseFlag(nullptr, nullptr));
}

bool Runtime::load(const ModLocation& location) {
    std::lock_guard lock(mutex);
    insideLoader = true;
    const bool connected = host.connect();
    insideLoader = false;
    if (!connected) { DABR_LOG(ERROR, "libpreloader.so has no hook API, not loading"); return false; }
    Settings::get().load(location.root);
    if (!menu.connect(location.owner)) { DABR_LOG(ERROR, "Could not register with the launcher's mod menu"); return false; }
    if (!Input::get().connect()) { DABR_LOG(ERROR, "Could not register input callbacks"); menu.disconnect(); return false; }
    auto* handle = dlopen("libpreloader.so", RTLD_NOW | RTLD_NOLOAD);
    const auto resolve = [&](const char* name) {
        auto* symbol = handle ? dlsym(handle, name) : nullptr;
        return symbol ? symbol : dlsym(RTLD_DEFAULT, name);
    };
    hudFlag = reinterpret_cast<Flag>(resolve("Java_org_levimc_launcher_preloader_PreloaderInput_nativeIsHudScreenOpen"));
    menuFlag = reinterpret_cast<Flag>(resolve("Java_org_levimc_launcher_preloader_PreloaderInput_nativeIsShowingMenu"));
    pauseFlag = reinterpret_cast<Flag>(resolve("Java_org_levimc_launcher_preloader_PreloaderInput_nativeIsPauseMenuOpen"));
    if (handle) dlclose(handle);
    if (!hudFlag) { DABR_LOG(ERROR, "The launcher does not report the HUD state, not loading"); menu.disconnect(); return false; }
    if (image.locate()) return true;
    // The game library is not loaded yet: watch the loader and install when it arrives.
    bool observed = false;
    if (auto* ordinary = dlsym(RTLD_DEFAULT, "dlopen")) observed |= host.install(ordinary, reinterpret_cast<void*>(openHook), reinterpret_cast<void**>(&openNext));
    if (auto* extended = dlsym(RTLD_DEFAULT, "android_dlopen_ext")) observed |= host.install(extended, reinterpret_cast<void*>(openExtHook), reinterpret_cast<void**>(&openExtNext));
    if (!observed) { DABR_LOG(ERROR, "libminecraftpe.so is not loaded and the loader cannot be watched"); menu.disconnect(); }
    return observed;
}
bool Runtime::install() {
    if (installed) { running.store(true, std::memory_order_release); return true; }
    if (!image.locate()) return true;
    if (!image.resolve(targets)) {
        DABR_LOG(ERROR, "This Minecraft build is not supported (see the messages above), the mod stays off");
        return false;
    }
    if (!installGameHooks(host, targets) || !installCameraHooks(host, targets) || !installHudHooks(host, targets)) {
        // The hooks that did go in stay pass-throughs (running is false); enabling again retries the rest.
        DABR_LOG(ERROR, "Could not install every hook, the mod stays off");
        running.store(false);
        return false;
    }
    installed = true;
    running.store(true, std::memory_order_release);
    DABR_LOG(INFO, "Hooks installed");
    return true;
}
bool Runtime::enable() {
    std::lock_guard lock(mutex);
    wanted.store(true, std::memory_order_release);
    return install();
}
bool Runtime::disable() {
    wanted.store(false, std::memory_order_release);
    running.store(false, std::memory_order_release);
    Input::get().allow(false);
    menu.frame(false, *Settings::get().snapshot());
    return true;
}
bool Runtime::unload() {
    disable();
    menu.disconnect();
    return true;
}
void Runtime::libraryLoaded(const char* path) {
    std::string_view name(path);
    const auto slash = name.find_last_of('/');
    if (slash != name.npos) name.remove_prefix(slash + 1);
    if (name != "libminecraftpe.so" || !wanted.load()) return;
    std::lock_guard lock(mutex);
    if (wanted.load()) install();
}
void Runtime::toggle() {
    const bool value = !Settings::get().snapshot()->modEnabled;
    if (Settings::get().change("mod_enabled", value ? "true" : "false")) {
        showMessage(std::string(value ? "§aEnabled §r" : "§cDisabled §r") + "Do a Barrel Roll");
        menu.enabled(value);
    }
}
}

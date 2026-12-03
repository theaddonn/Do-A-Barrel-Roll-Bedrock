#pragma once

#include "Host.hpp"
#include "Image.hpp"
#include "Menu.hpp"
#include "Metadata.hpp"
#include <atomic>
#include <mutex>

namespace dabr {
// Lifecycle, as driven by the launcher:
//   load    connects to the launcher (hooks, mod menu, input) and reads the settings. No game hooks yet.
//   enable  resolves the game functions and hooks them, once libminecraftpe.so is loaded.
//   disable turns the hooks into pass-throughs; the client update hook then drops the flight state.
//   unload  is disable plus leaving the mod menu. It does NOT unhook: the hooks stay installed as
//           pass-throughs until the process ends, see Host.hpp for why that is the safe choice.
class Runtime {
public:
    static Runtime& get();
    bool load(const ModLocation&);
    bool enable();
    bool disable();
    bool unload();
    bool active() const;
    bool hudTop() const;
    const Targets& native() const;
    void libraryLoaded(const char*);
    void toggle();
    Menu& modMenu();
private:
    bool install();
    std::mutex mutex;
    Host host;
    Image image;
    Menu menu;
    Targets targets;
    std::atomic_bool wanted{}, running{};
    bool installed{};
    using Flag = unsigned char (*)(void*, void*);
    Flag hudFlag{}, menuFlag{}, pauseFlag{};
};
}

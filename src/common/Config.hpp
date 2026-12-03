#pragma once

// Port of the client-side parts of nl.enjarai.doabarrelroll.config.ModConfig. Banking and control-surface
// efficacy formulas are the hardcoded Java defaults (see FlightController).
//
// One struct for every platform. A few keys only mean something on one of them (thrust and the horizon on
// Windows, touch and launcher keybinds on Android): those are only written by that platform, but save() keeps
// whatever else is already in the file, so a config can be copied between platforms without losing keys.

#include <array>
#include <cstddef>
#include <filesystem>
#include <nlohmann/json_fwd.hpp>
#include <string>

namespace do_a_barrel_roll::core {

enum class ActivationBehaviour {
    Vanilla,      // normal glide activation
    TripleJump,   // vanilla activation cancelled until the third jump press
    Hybrid,       // vanilla activation, mod takes over after a third jump press
    HybridToggle, // like Hybrid, the third jump press toggles mod control
};

/// Java defaults: pitch 1, yaw 0.4, roll 1.
struct Sensitivity {
    double pitch = 1.0;
    double yaw   = 0.4;
    double roll  = 1.0;
};

/// Which platform-specific keys toJson() writes. readJson() always accepts all of them.
enum class Platform { Windows, Android };
#if defined(__ANDROID__)
inline constexpr Platform kPlatform = Platform::Android;
#else
inline constexpr Platform kPlatform = Platform::Windows;
#endif

/// Actions that can be bound to a key or an on-screen button on Android, in `android.keybinds` order.
enum class Action : std::size_t { ToggleEnabled, PitchUp, PitchDown, YawLeft, YawRight, RollLeft, RollRight };
inline constexpr std::size_t                           kActionCount = 7;
inline constexpr std::array<const char*, kActionCount> kActionNames{
    "toggle_enabled", "pitch_up", "pitch_down", "yaw_left", "yaw_right", "roll_left", "roll_right",
};

struct Config {
    int formatVersion = 2;

    // general
    bool modEnabled = true;

    // general.controls
    bool                switchRollAndYaw      = false; // false: mouse X rolls, true: mouse X yaws
    bool                invertPitch           = false;
    bool                momentumBasedMouse    = false;
    double              momentumMouseDeadzone = 0.2;
    bool                showMomentumWidget    = true;
    ActivationBehaviour activationBehaviour   = ActivationBehaviour::Vanilla;
    bool                disableWhenSubmerged  = true;

    // general.hud (Windows only)
    bool showHorizon = false;

    // general.banking
    bool   enableBanking                  = true;
    double bankingStrength                = 20.0;
    bool   simulateControlSurfaceEfficacy = false;
    bool   automaticRighting              = false;
    double rightingStrength               = 50.0;

    // general.thrust (Windows only)
    bool   enableThrust       = false;
    double maxThrust          = 2.0;
    double thrustAcceleration = 0.1;
    bool   thrustParticles    = true;

    // general.misc (the last three are Bedrock-only; easter eggs and remote thrust are Windows only)
    bool   enableEasterEggs  = true;
    bool   thrustAllowRemote = false; // apply thrust without an in-process server (rubber-bands)
    bool   enableGamepad     = true;  // right stick pitch/roll, bumpers yaw, triggers thrust (Windows: XInput)
    double gamepadDeadzone   = 0.15;  // radial stick deadzone, 0..1

    // sensitivity.camera_smoothing: 0 disables smoothing for that axis; larger is smoother (more lag).
    Sensitivity smoothing{1.0, 2.5, 1.0};
    // sensitivity.desktop / sensitivity.controller
    Sensitivity desktop;
    Sensitivity controller;
    // sensitivity.touch (Android only): look gestures on the touch screen
    Sensitivity touch;

    // android (Android only)
    bool   touchButtons  = true; // show the on-screen flight buttons while flying
    double buttonOpacity = 70.0; // percent, 10..100
    /// android.keybinds: Android key codes (AKEYCODE_*), 0 = unbound. Indexed by Action.
    std::array<int, kActionCount> bindings{37 /* I */, 0, 0, 29 /* A */, 32 /* D */, 0, 0};

    /// Server overrides, never saved: they shadow the user's values while connected to a server mod.
    bool serverForceEnabled = false;
    bool serverBlockThrust  = false;

    [[nodiscard]] bool effectiveEnabled() const { return modEnabled || serverForceEnabled; }
    [[nodiscard]] bool effectiveThrust() const { return enableThrust && !serverBlockThrust; }

    /// The Java mod's nested JSON layout, with the keys `platform` uses.
    [[nodiscard]] nlohmann::json toJson(Platform platform = kPlatform) const;
    /// Missing, unknown or wrongly typed keys keep their current value.
    void readJson(const nlohmann::json& root);

    /// Loads the JSON layout. Missing file, missing or unknown keys keep defaults.
    /// Returns false only if the file exists but is unparsable.
    bool load(const std::filesystem::path& path);
    /// Writes pretty-printed JSON, creating parent dirs. Keys already in the file that this platform does not
    /// write are kept, and the file is left untouched if nothing would change. Returns false on I/O failure.
    bool save(const std::filesystem::path& path) const;
};

[[nodiscard]] const char* toString(ActivationBehaviour b);

} // namespace do_a_barrel_roll::core

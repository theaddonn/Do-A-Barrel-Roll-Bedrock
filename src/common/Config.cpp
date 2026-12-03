#include "common/Config.hpp"

#include <fstream>
#include <nlohmann/json.hpp>

namespace do_a_barrel_roll::core {

using nlohmann::json;

const char* toString(ActivationBehaviour b) {
    switch (b) {
    case ActivationBehaviour::TripleJump:
        return "TRIPLE_JUMP";
    case ActivationBehaviour::Hybrid:
        return "HYBRID";
    case ActivationBehaviour::HybridToggle:
        return "HYBRID_TOGGLE";
    default:
        return "VANILLA";
    }
}

namespace {

ActivationBehaviour parseBehaviour(const std::string& s, ActivationBehaviour fallback) {
    if (s == "VANILLA") return ActivationBehaviour::Vanilla;
    if (s == "TRIPLE_JUMP") return ActivationBehaviour::TripleJump;
    if (s == "HYBRID") return ActivationBehaviour::Hybrid;
    if (s == "HYBRID_TOGGLE") return ActivationBehaviour::HybridToggle;
    return fallback;
}

// Type-tolerant getters: a wrongly typed value keeps the default instead of throwing.
template <typename T>
void get(const json& j, const char* key, T& out) {
    if (!j.is_object()) return;
    auto it = j.find(key);
    if (it == j.end()) return;
    try {
        out = it->get<T>();
    } catch (...) {}
}

const json& sub(const json& j, const char* key) {
    static const json empty = json::object();
    if (!j.is_object()) return empty;
    auto it = j.find(key);
    return it == j.end() ? empty : *it;
}

void readSens(const json& j, Sensitivity& s) {
    get(j, "pitch", s.pitch);
    get(j, "yaw", s.yaw);
    get(j, "roll", s.roll);
}

json writeSens(const Sensitivity& s) { return json{{"pitch", s.pitch}, {"yaw", s.yaw}, {"roll", s.roll}}; }

} // namespace

void Config::readJson(const json& root) {
    get(root, "format_version_do_not_edit", formatVersion);
    const json& general = sub(root, "general");
    get(general, "mod_enabled", modEnabled);

    const json& c = sub(general, "controls");
    get(c, "switch_roll_and_yaw", switchRollAndYaw);
    get(c, "invert_pitch", invertPitch);
    get(c, "momentum_based_mouse", momentumBasedMouse);
    get(c, "momentum_mouse_deadzone", momentumMouseDeadzone);
    get(c, "show_momentum_widget", showMomentumWidget);
    get(c, "disable_when_submerged", disableWhenSubmerged);
    std::string beh;
    get(c, "activation_behaviour", beh);
    activationBehaviour = parseBehaviour(beh, activationBehaviour);

    get(sub(general, "hud"), "show_horizon", showHorizon);

    const json& b = sub(general, "banking");
    get(b, "enable_banking", enableBanking);
    get(b, "banking_strength", bankingStrength);
    get(b, "simulate_control_surface_efficacy", simulateControlSurfaceEfficacy);
    get(b, "automatic_righting", automaticRighting);
    get(b, "righting_strength", rightingStrength);

    const json& t = sub(general, "thrust");
    get(t, "enable_thrust", enableThrust);
    get(t, "max_thrust", maxThrust);
    get(t, "thrust_acceleration", thrustAcceleration);
    get(t, "thrust_particles", thrustParticles);

    const json& misc = sub(general, "misc");
    get(misc, "enable_easter_eggs", enableEasterEggs);
    get(misc, "enable_gamepad", enableGamepad);
    get(misc, "gamepad_deadzone", gamepadDeadzone);
    get(misc, "thrust_allow_remote", thrustAllowRemote);

    const json& s = sub(root, "sensitivity");
    readSens(sub(s, "camera_smoothing"), smoothing);
    readSens(sub(s, "desktop"), desktop);
    readSens(sub(s, "controller"), controller);
    readSens(sub(s, "touch"), touch);

    const json& android = sub(root, "android");
    get(android, "touch_buttons", touchButtons);
    get(android, "button_opacity", buttonOpacity);
    const json& keys = sub(android, "keybinds");
    for (std::size_t i = 0; i < kActionCount; ++i) get(keys, kActionNames[i], bindings[i]);
}

json Config::toJson(Platform platform) const {
    json root = {
        {"format_version_do_not_edit", 2},
        {"general",
         {{"mod_enabled", modEnabled},
          {"controls",
           {{"switch_roll_and_yaw", switchRollAndYaw},
            {"invert_pitch", invertPitch},
            {"momentum_based_mouse", momentumBasedMouse},
            {"momentum_mouse_deadzone", momentumMouseDeadzone},
            {"show_momentum_widget", showMomentumWidget},
            {"activation_behaviour", toString(activationBehaviour)},
            {"disable_when_submerged", disableWhenSubmerged}}},
          {"banking",
           {{"enable_banking", enableBanking},
            {"banking_strength", bankingStrength},
            {"simulate_control_surface_efficacy", simulateControlSurfaceEfficacy},
            {"automatic_righting", automaticRighting},
            {"righting_strength", rightingStrength}}},
          {"misc", {{"enable_gamepad", enableGamepad}, {"gamepad_deadzone", gamepadDeadzone}}}}},
        {"sensitivity",
         {{"camera_smoothing", writeSens(smoothing)},
          {"desktop", writeSens(desktop)},
          {"controller", writeSens(controller)}}},
    };
    json& general = root["general"];
    if (platform == Platform::Android) {
        root["sensitivity"]["touch"] = writeSens(touch);
        json& android                = root["android"];
        android["touch_buttons"]     = touchButtons;
        android["button_opacity"]    = buttonOpacity;
        for (std::size_t i = 0; i < kActionCount; ++i) android["keybinds"][kActionNames[i]] = bindings[i];
    } else {
        general["hud"]    = {{"show_horizon", showHorizon}};
        general["thrust"] = {
            {"enable_thrust", enableThrust},
            {"max_thrust", maxThrust},
            {"thrust_acceleration", thrustAcceleration},
            {"thrust_particles", thrustParticles},
        };
        general["misc"]["enable_easter_eggs"]  = enableEasterEggs;
        general["misc"]["thrust_allow_remote"] = thrustAllowRemote;
    }
    return root;
}

bool Config::load(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) return true; // no file: defaults
    json root = json::parse(in, nullptr, /*allow_exceptions=*/false);
    if (root.is_discarded() || !root.is_object()) return false;
    readJson(root);
    return true;
}

bool Config::save(const std::filesystem::path& path) const {
    json root = toJson();
    {
        // Keep what is in the file but not ours to write: keys of the other platform or of a newer version.
        std::ifstream in(path);
        json onDisk = in ? json::parse(in, nullptr, /*allow_exceptions=*/false) : json();
        if (onDisk.is_object()) {
            json merged = onDisk;
            merged.merge_patch(root);
            if (merged == onDisk) return true;
            root = std::move(merged);
        }
    }

    std::error_code ec;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), ec);
    // Write next to the file and rename over it, so a crash mid-write cannot leave a truncated config.
    auto temporary  = path;
    temporary      += ".tmp";
    {
        std::ofstream out(temporary, std::ios::trunc);
        if (!out) return false;
        out << root.dump(2) << '\n';
        out.flush();
        if (!out) return false;
    }
    std::filesystem::rename(temporary, path, ec);
    if (ec) std::filesystem::remove(temporary, ec);
    return !ec;
}

} // namespace do_a_barrel_roll::core

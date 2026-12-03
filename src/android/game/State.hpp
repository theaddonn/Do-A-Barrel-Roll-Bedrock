#pragma once

#include "common/FlightController.hpp"
#include "runtime/Input.hpp"
#include <chrono>

namespace dabr {
// Threads. FlightState belongs to the game-side hooks: the client update, the local player tick, the two turn
// hooks and the glide-start check. Those are the same functions the Windows hooks sit on, where everything
// runs on the client main thread, and the port assumes the same here; nothing in FlightState is locked.
//
// The render-side hooks (camera setup, player model, HUD and cursor) never touch FlightState. They read a
// RenderView, a small copy published under a lock once per client update. That part therefore stays correct
// if Android renders on another thread than it updates on, which has not been checked on a device.

/// What the render-side hooks need to know about the flight state.
struct RenderView {
    void* client{};
    void* player{};
    double pitch{}, yaw{};  // the look the mod owns, valid while cameraOverride
    float cameraRoll{};
    bool cameraOverride{};  // the mod owns the camera this frame
    bool momentumWidget{};  // flying with momentum steering and its widget enabled
    core::Vec2 turnVec;     // momentum vector for the widget
};
/// Copy of the last published view. Any thread.
RenderView renderView();

struct FlightState {
    core::Config config;
    core::FlightController controller{config};
    void* client{};
    void* player{};
    void* level{};
    void* dimension{};
    FlightInput input;
    double mouseX{}, mouseY{};
    double pitch{}, yaw{};
    float cameraRoll{};
    bool ownValid{}, cameraOverride{}, hudVisible{};
    std::chrono::steady_clock::time_point lastFrame{}, lastTick{};
    void reset();
    /// Makes the current state visible to the render-side hooks.
    void publish() const;
};
FlightState& flight();
}

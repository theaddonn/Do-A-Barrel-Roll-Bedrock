#include "Hud.hpp"
#include "common/Hud.hpp"
#include "game/Hooks.hpp"
#include "game/State.hpp"
#include "runtime/Runtime.hpp"
#include <atomic>
#include <cmath>

namespace dabr {
namespace {
UiRenderFn renderNext{};
CursorRenderFn cursorNext{};
constexpr std::int64_t never = -1000000;
std::atomic<std::int64_t> lastCursor{never};
// Whether the momentum widget is to be drawn. Nothing is locked or read from the game while the mod is off.
bool momentum(RenderView& view) {
    if (!Runtime::get().active() || !Runtime::get().hudTop()) return false;
    view = renderView();
    return view.momentumWidget;
}
void pixel(void* context, float x, float y, bool halo) {
    const auto fill = Runtime::get().native().uiFill;
    if (!fill) return;
    const Rect rect = halo ? Rect{x - 1, x + 2, y - 1, y + 2} : Rect{x, x + 1, y, y + 1};
    fill(context, rect, halo ? Color{0, 0, 0, 1} : Color{}, halo ? 0.5f : 1.0f);
}
void renderHook(void* screen, void* context) {
    renderNext(screen, context);
    RenderView view;
    if (!context || !momentum(view) || nowMs() - lastCursor.load() >= 250) return;
    // Only a MinecraftUIRenderContext itself: its two functions used below were found in exactly this vtable,
    // so calling them directly is what a virtual call on this object would do.
    if (read<void**>(context) != Runtime::get().native().uiVtable) return;
    const auto getClip = Runtime::get().native().uiClip;
    if (!getClip) return;
    const auto clip = getClip(context);
    const float width = clip.right - clip.left, height = clip.bottom - clip.top;
    if (!std::isfinite(width) || !std::isfinite(height) || width < 16 || height < 16 || width > 16384 || height > 16384) return;
    const auto w = static_cast<int>(width), h = static_cast<int>(height);
    auto widget = core::momentumWidget(w, h, view.turnVec);
    if (!widget.hasLine) return;
    ++widget.line.y0;
    ++widget.line.y1;
    const auto& line = widget.line;
    for (const bool halo : {true, false})
        core::forBresenhamLine(line.x0, line.y0, line.x1, line.y1, [&](int x, int y) { pixel(context, static_cast<float>(x) + clip.left, static_cast<float>(y) + clip.top, halo); });
}
// The vanilla crosshair is centred from its owner's size, so shrinking that size around the original call
// moves it (same trick as the Windows HudCursorRenderer hook). The size is written into game memory at a
// hand-found offset: only do it if the value there looks like a control size.
bool plausible(Vec2 size) {
    return std::isfinite(size.x) && std::isfinite(size.y) && size.x >= 0 && size.y >= 0 && size.x <= 16384 && size.y <= 16384;
}
void cursorHook(void* self, void* context, void* client, void* owner, int pass) {
    RenderView view;
    if (!owner || !momentum(view)) { cursorNext(self, context, client, owner, pass); return; }
    const auto original = read<Vec2>(owner, build::field::ControlSize);
    if (!plausible(original)) { cursorNext(self, context, client, owner, pass); return; }
    const auto widget = core::momentumWidget(0, 0, view.turnVec);
    const Vec2 shifted{original.x - 2.0f * widget.crosshairOffsetX, original.y - 2.0f * widget.crosshairOffsetY};
    write(owner, build::field::ControlSize, shifted);
    cursorNext(self, context, client, owner, pass);
    write(owner, build::field::ControlSize, original);
    lastCursor.store(nowMs());
}
}
void clearHud() { lastCursor.store(never); }
bool installHudHooks(Host& host, const Targets& target) {
    return host.install(reinterpret_cast<void*>(target.uiRender), reinterpret_cast<void*>(renderHook), reinterpret_cast<void**>(&renderNext)) &&
        host.install(reinterpret_cast<void*>(target.cursor), reinterpret_cast<void*>(cursorHook), reinterpret_cast<void**>(&cursorNext));
}
}

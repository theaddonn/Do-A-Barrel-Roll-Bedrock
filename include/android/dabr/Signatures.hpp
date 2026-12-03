#pragma once

#include <array>
#include <cstddef>
#include <string_view>

// Byte signatures for libminecraftpe.so (arm64-v8a), see Build.hpp for the builds they belong to.
//
// Every pattern starts at the first instruction of its function; "??" is any byte. The patterns were generated
// from builds that come with symbols, and each entry names the function it was made from. Everything position
// dependent (branch and call targets, adrp pages and their page offsets) is left open.
//  - Code: the functions the mod hooks or calls. To keep them matching across patch releases, only the bytes
//    that are also the same in a later game version (1.26.70) are fixed; each is cut to the shortest prefix
//    that matches exactly once (or, for the entries selected by a call, that leaves the right one), plus four
//    instructions.
//  - Layout: game code that reads the fields listed in Build.hpp. Here the offsets are fixed bytes, so these
//    only match a game that stores its data where the mod expects it; 1.26.70, for one, does not.
// runtime/Image.cpp resolves them, all or nothing.
namespace dabr::build {
enum class Symbol {
    ActionBar, Update, Tick, ApplyTurn, LocalTurn, PlayerFromEntity, LocalPlayer, SetupCamera, CameraEntity,
    CameraLookup, CameraComponent, RenderPrep, Render, TryGlide, ModelRotation, Gamepad, UiRender, UiFill,
    UiClip, Cursor, OnGround, InWater, IsGliding, FallFlyTicks,
    Count
};
/// For log messages, in Symbol order.
inline constexpr std::array<std::string_view, static_cast<std::size_t>(Symbol::Count)> SymbolNames{
    "ActionBar", "Update", "Tick", "ApplyTurn", "LocalTurn", "PlayerFromEntity", "LocalPlayer", "SetupCamera",
    "CameraEntity", "CameraLookup", "CameraComponent", "RenderPrep", "Render", "TryGlide", "ModelRotation",
    "Gamepad", "UiRender", "UiFill", "UiClip", "Cursor", "OnGround", "InWater", "IsGliding", "FallFlyTicks",
};

/// A function found by the bytes at its entry. With `calls` == Symbol::Count the pattern must match exactly
/// once. Otherwise the function has look-alikes that differ only in what they call, and the match that calls
/// `calls` (an earlier entry) is the one.
struct CodeSpec { Symbol id, calls; std::string_view pattern; };
/// The function called by the `bl` at `offset` bytes into `source`. Where `id` has no pattern, its first entry
/// here finds it; every other entry must then reach the same function, or nothing resolves.
struct CallSpec { Symbol id, source; std::size_t offset; };
/// Game code that uses the fields named in `proves` at the offsets Build.hpp has for them. It has to be there,
/// at the start of a function (some of these exist more than once: const and non-const overloads, or one copy
/// per template argument); nothing in it is hooked or called.
struct LayoutSpec { std::string_view function, proves, pattern; };

inline constexpr std::array<CodeSpec, 22> Code{{
    // GuiData::setActionBarMessage(std::string const&, std::optional<std::string> const&)
    {Symbol::ActionBar, Symbol::Count,
        "FF 83 02 D1 FD 7B 07 A9 F5 43 00 F9 F4 4F 09 A9 FD C3 01 91 55 D0 3B D5 F3 03 00 AA F4 03 02 AA A8 16 40 F9 E2 03 1F 2A A8 83 1F F8 00 50 40 F9 08 00 40 F9 09 ?? ?? F9 E8 83 00 91 20 01 3F D6 88 62 40 39 ?? ?? ?? 36 60 52 40 F9 08 00 40 F9 09 ?? ?? F9 E8 23 00 91 E1 03 14 AA E2 03 1F 2A 20 01 3F D6 E8 2B 41 A9 E9 93 40 F8 E9 93 03 F8"},
    // ClientInstance::update(bool, bool)
    {Symbol::Update, Symbol::Count,
        "E8 0F 1C FC FD FB 00 A9 FC 0F 00 F9 F6 57 02 A9 F4 4F 03 A9 FD 23 00 91 FF C3 12 D1 56 D0 3B D5 F5 03 02 2A F3 03 00 AA C8 16 40 F9"},
    // LocalPlayer::normalTick()
    {Symbol::Tick, Symbol::Count,
        "E8 0F 1B FC FD FB 00 A9 FC 0F 00 F9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 23 00 91 FF C3 0A D1 56 D0 3B D5 F3 03 00 AA C8 16 40 F9 A8 03 1F F8"},
    // LocalPlayer::_applyTurnDelta(Vec2 const&)
    {Symbol::ApplyTurn, Symbol::Count,
        "FF C3 02 D1 E8 33 00 FD FD 7B 07 A9 F8 5F 08 A9 F6 57 09 A9 F4 4F 0A A9 FD C3 01 91 56 D0 3B D5 F3 03 00 AA F4 03 01 AA C8 16 40 F9 A8 83 1E F8 00 ?? 46 F9 08 00 40 F9 09 ?? ?? F9 E8 83 00 91 20 01 3F D6"},
    // LocalPlayer::localPlayerTurn(Vec2 const&)
    {Symbol::LocalTurn, Symbol::Count,
        "FF 83 01 D1 EB 2B 01 6D E9 23 02 6D FD 7B 03 A9 F6 57 04 A9 F4 4F 05 A9 FD C3 00 91 55 D0 3B D5 F3 03 00 AA A8 16 40 F9 E8 07 00 F9 08 00 40 F9"},
    // LocalPlayer::tryGetFromEntity(EntityContext&, bool)
    {Symbol::PlayerFromEntity, Symbol::Count,
        "FD 7B BD A9 F5 0B 00 F9 F4 4F 02 A9 FD 03 00 91 F3 03 00 AA 00 04 40 F9 F4 03 01 2A 01 67 8F 52 75 12 40 B9 81 96 B5 72 ?? ?? ?? ?? ?? ?? ?? B4"},
    // ClientInstance::getLocalPlayer() const
    {Symbol::LocalPlayer, Symbol::PlayerFromEntity,
        "FF 43 01 D1 FD 7B 03 A9 F3 23 00 F9 FD C3 00 91 53 D0 3B D5 E8 03 00 AA E0 23 00 91 69 16 40 F9 01 ?? 09 91 A9 83 1F F8 ?? ?? ?? ?? E0 23 00 91"},
    // LevelRendererPlayer::setupCamera(mce::Camera&, float)
    {Symbol::SetupCamera, Symbol::Count,
        "FF 83 04 D1 EF 3B 08 6D ED 33 09 6D EB 2B 0A 6D E9 23 0B 6D FD 7B 0C A9 FC 6B 00 F9 FA 67 0E A9 F8 5F 0F A9 F6 57 10 A9 F4 4F 11 A9 FD 03 03 91 59 D0 3B D5 F3 03 00 AA E0 03 01 AA 28 17 40 F9 F7 03 01 AA A8 83 1B F8"},
    // CameraAccessUtils::_getGameCameraEntity(EntityRegistry&)
    {Symbol::CameraEntity, Symbol::Count,
        "FF C3 02 D1 FD 7B 05 A9 FC 6F 06 A9 FA 67 07 A9 F8 5F 08 A9 F6 57 09 A9 F4 4F 0A A9 FD 43 01 91 5A D0 3B D5 F3 03 08 AA A1 3C 9B 52 48 17 40 F9 F4 03 00 AA 00 C0 00 91 E1 D8 B3 72"},
    // CameraAccessUtils::_getGameCameraCameraComponent(EntityRegistry&)
    {Symbol::CameraLookup, Symbol::CameraEntity,
        "FF C3 01 D1 FD 7B 05 A9 F4 4F 06 A9 FD 43 01 91 54 D0 3B D5 88 16 40 F9 A8 83 1F F8 E8 23 00 91 ?? ?? ?? ?? E0 A3 00 91 E1 23 00 91"},
    // CameraAccessUtils::getGameCameraCameraComponent(IClientInstance&)
    {Symbol::CameraComponent, Symbol::CameraLookup,
        "FF 83 01 D1 FD 7B 03 A9 F6 57 04 A9 F4 4F 05 A9 FD C3 00 91 56 D0 3B D5 C8 16 40 F9 A8 83 1F F8 08 00 40 F9 09 ?? 42 F9 E8 03 00 91 20 01 3F D6 E8 03 40 F9"},
    // InGamePlayScreen::_renderLevelPrep(ScreenContext&, LevelRenderer&, Actor&)
    {Symbol::RenderPrep, Symbol::Count,
        "EB 2B B8 6D E9 23 01 6D FD 7B 02 A9 FC 6F 03 A9 FA 67 04 A9 F8 5F 05 A9 F6 57 06 A9 F4 4F 07 A9 FD 83 00 91 FF 03 0B D1 59 D0 3B D5 F6 03 03 AA F5 03 02 AA 28 17 40 F9 F4 03 01 AA"},
    // InGamePlayScreen::render(ScreenContext&, FrameRenderObject const&)
    {Symbol::Render, Symbol::Count,
        "FF 03 02 D1 FD 7B 03 A9 F9 23 00 F9 F8 5F 05 A9 F6 57 06 A9 F4 4F 07 A9 FD C3 00 91 59 D0 3B D5 F4 03 02 AA F3 03 01 AA 28 17 40 F9 F5 03 00 AA A8 83 1F F8"},
    // Player::tryStartGliding()
    {Symbol::TryGlide, Symbol::Count,
        "FF 03 03 D1 E8 4B 00 FD FD 7B 0A A9 F4 4F 0B A9 FD 83 02 91 54 D0 3B D5 F3 03 00 AA 88 16 40 F9 A8 83 1E F8 08 00 40 F9 08 01 40 F9 00 01 3F D6 ?? ?? ?? ?? ?? ?? ?? 37"},
    // ActorRenderData::getDamageOrGlidingXYRotation(Mob const&, float, bool)
    {Symbol::ModelRotation, Symbol::Count,
        "EA 0F 1C FC E9 23 01 6D FD 7B 02 A9 F4 4F 03 A9 FD 83 00 91 F4 03 01 2A 08 40 20 1E F3 03 00 AA ?? ?? ?? ?? ?? ?? ?? 36"},
    // GameController::getNextEvent(void const*)
    {Symbol::Gamepad, Symbol::Count,
        "FD 7B BE A9 F3 0B 00 F9 FD 03 00 91 09 A8 40 A9 F3 03 08 AA 3F 01 0A EB ?? ?? ?? 54 08 3F 8F 52 2B 01 40 F9 7F 01 01 EB ?? ?? ?? 54 29 01 08 8B"},
    // ScreenView::render(UIRenderContext&)
    {Symbol::UiRender, Symbol::Count,
        "E8 0F 19 FC FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF ?? 07 D1 48 D0 3B D5 FB 03 01 AA F3 03 00 AA E8 ?? 00 F9 08 15 40 F9 A8 83 1D F8"},
    // MinecraftUIRenderContext::fillRectangle(RectangleArea const&, mce::Color const&, float)
    {Symbol::UiFill, Symbol::Count,
        "FF 83 01 D1 E8 13 00 FD FD 7B 03 A9 F6 57 04 A9 F4 4F 05 A9 FD C3 00 91 56 D0 3B D5 08 40 20 1E F3 03 02 AA C8 16 40 F9 F4 03 01 AA F5 03 00 AA E8 0F 00 F9 ?? ?? ?? ?? 61 02 40 FD"},
    // MinecraftUIRenderContext::getFullClippingRectangle() const
    {Symbol::UiClip, Symbol::Count,
        "FF 03 01 D1 FD 7B 02 A9 F4 4F 03 A9 FD 83 00 91 53 D0 3B D5 68 16 40 F9 A8 83 1F F8 14 08 40 F9 88 4A 40 F9 ?? ?? ?? B5 ?? ?? ?? ?? ?? ?? ?? 91"},
    // HudCursorRenderer::render(MinecraftUIRenderContext&, IClientInstance&, UIControl&, int)
    {Symbol::Cursor, Symbol::Count,
        "E9 23 B9 6D FD 7B 01 A9 FC 6F 02 A9 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 43 00 91 FF 43 12 D1 5C D0 3B D5 F4 03 00 AA 00 40 00 91 88 17 40 F9"},
    // ActorCollision::isOnGround(EntityContext const&)
    {Symbol::OnGround, Symbol::Count,
        "FD 7B BE A9 F3 0B 00 F9 FD 03 00 91 08 04 40 F9 01 14 8F 52 13 10 40 B9 01 52 B8 72 E0 03 08 AA"},
    // ActorEnvironment::getIsInWater(EntityContext const&)
    {Symbol::InWater, Symbol::Count,
        "FD 7B BE A9 F3 0B 00 F9 FD 03 00 91 08 04 40 F9 21 E7 93 52 13 10 40 B9 01 1D AF 72 E0 03 08 AA"},
}};
// IsGliding is Mob::isGliding() const; FallFlyTicks is Mob::getGlidingTicks() const.
inline constexpr std::array<CallSpec, 5> Calls{{
    {Symbol::OnGround, Symbol::TryGlide, 0x30},
    {Symbol::FallFlyTicks, Symbol::TryGlide, 0x3c},
    {Symbol::IsGliding, Symbol::TryGlide, 0x8c},
    {Symbol::IsGliding, Symbol::ModelRotation, 0x60},
    {Symbol::FallFlyTicks, Symbol::ModelRotation, 0x80},
}};
inline constexpr std::array<LayoutSpec, 9> Layout{{
    {"Actor::getLevel() const", "ActorLevel",
        "FD 7B BE A9 F3 0B 00 F9 FD 03 00 91 08 FC 40 F9 F3 03 00 AA ?? ?? ?? B4 60 FE 40 F9 F3 0B 40 F9 FD 7B C2 A8 C0 03 5F D6"},
    {"Actor::getDimension() const", "ActorDimension",
        "FF 43 01 D1 FD 7B 02 A9 F5 1B 00 F9 F4 4F 04 A9 FD 83 00 91 55 D0 3B D5 F4 03 00 AA A8 16 40 F9 A8 83 1F F8 00 F8 40 F9 FF FF 00 A9 ?? ?? ?? B4 ?? ?? ?? ?? F3 03 00 AA E0 0B 00 F9 ?? ?? ?? B4 94 F6 40 F9 F4 07 00 F9"},
    {"Actor::setPosDelta(Vec3 const&)", "ActorState, Velocity",
        "08 18 41 F9 29 08 40 B9 2A 00 40 F9 09 21 00 B9 0A 0D 00 F9 C0 03 5F D6"},
    {"Actor::setRotationDirectly(Vec2 const&)", "ActorRotation",
        "08 20 41 F9 20 00 40 FD 00 01 00 FD C0 03 5F D6"},
    {"CameraDirectLookSystem::_tick(CameraComponent&, CameraDirectLookComponent&)", "CameraOrientation",
        "ED 33 BB 6D EB 2B 01 6D E9 23 02 6D FD 7B 03 A9 F4 4F 04 A9 FD C3 00 91 20 08 40 BD 21 00 40 BD F3 03 01 AA F4 03 00 AA 20 28 20 1E 20 00 00 BD ?? ?? ?? ?? 01 10 6C 1E 63 06 40 BD 02 E4 00 2F 60 02 00 BD 21 40 62 1E 68 08 21 1E 09 08 21 1E 4A 08 21 1E 00 41 20 1E ?? ?? ?? ?? 0B 40 20 1E 20 41 20 1E ?? ?? ?? ?? 0C 40 20 1E 40 41 20 1E ?? ?? ?? ?? 0D 40 20 1E 00 41 20 1E ?? ?? ?? ?? 08 40 20 1E 20 41 20 1E ?? ?? ?? ?? 09 40 20 1E 40 41 20 1E ?? ?? ?? ?? 01 09 2C 1E 62 09 29 1E 63 09 2C 1E 04 09 29 1E 25 08 2D 1E 46 08 20 1E 42 08 2D 1E 21 08 20 1E 67 08 2D 1E 90 08 20 1E 60 08 20 1E 83 08 2D 1E A4 38 26 1E 41 28 21 1E E2 28 30 1E 00 38 23 1E 84 06 05 2D 80 0A 06 2D 7F 0A 00 B9"},
    {"ClientInstance::getGuiData()", "ClientGuiData",
        "FD 7B BD A9 F5 0B 00 F9 F4 4F 02 A9 FD 03 00 91 15 34 43 F9 F3 03 08 AA ?? ?? ?? B5"},
    {"PlayerMoveInput::isSneakDown(EntityContext const&)", "ContextRegistry, ContextEntity, StorageSparse, StoragePages, MoveInputSize",
        "FF C3 00 D1 FD 7B 01 A9 F4 4F 02 A9 FD 43 00 91 54 D0 3B D5 E1 10 83 52 88 16 40 F9 61 31 A0 72 E8 07 00 F9 08 04 40 F9 13 10 40 B9 E0 03 08 AA ?? ?? ?? ?? ?? ?? ?? B4 08 A8 40 A9 69 46 4B D3 4A 01 08 CB 3F 0D 8A EB ?? ?? ?? 54 08 79 69 F8 ?? ?? ?? B4 69 46 40 92 29 29 40 92 08 79 69 B8 69 36 0E 12 08 01 09 4A E9 43 1F 32 1F 01 09 6B ?? ?? ?? 54 E1 13 00 91 F3 07 00 B9 F3 03 00 AA ?? ?? ?? ?? 08 FC 44 D3 69 2A 40 F9 08 E1 7D 92 28 69 68 F8 ?? ?? ?? B4 09 18 40 92 8A 0C 80 52 E1 03 1F 2A 20 21 AA 9B"},
    {"MoveInputComponent::checkFlag(Flag) const", "MoveInputFlags",
        "28 7C 40 93 29 0C 00 12 08 FD 44 D3 08 04 08 8B 08 C1 40 79 08 25 C9 1A 00 01 00 12 C0 03 5F D6"},
    {"entt::basic_registry<EntityId>::assure<MoveInputComponent>(unsigned) const", "RegistryBuckets, RegistryNodes, RegistryNodeStride, RegistryNodeKey, RegistryNodeStorage",
        "FD 7B BD A9 F5 0B 00 F9 F4 4F 02 A9 FD 03 00 91 09 A0 43 A9 F3 03 00 AA F4 03 01 2A 08 01 09 CB 15 FD 43 93 A8 06 00 D1 A9 02 08 CA 3F 01 08 EB ?? ?? ?? 54 ?? ?? ?? ?? ?? ?? ?? 91 ?? ?? ?? ?? ?? ?? ?? 91 ?? ?? ?? ?? ?? ?? ?? 91 ?? ?? ?? ?? ?? ?? ?? 91 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 36 ?? ?? ?? ?? E8 03 14 2A A9 06 00 51 6A 1E 40 F9 28 01 08 8A 55 0D 08 8B 68 2A 40 F9 A9 02 40 F9 3F 05 00 B1 ?? ?? ?? 54 15 15 09 8B A9 0A 40 B9 3F 01 14 6B ?? ?? ?? 54 68 2E 40 F9 BF 02 08 EB ?? ?? ?? 54 A8 0A 40 F9"},
}};
}

#pragma once

// Everything in here is tied to the build of libminecraftpe.so (arm64-v8a).
//
// Target: Minecraft 1.26.60 to 1.26.6x, the versions resources/android/manifest.json lists (the Windows build
// is on the same game version). The launcher only offers the mod for game versions listed there, so change
// both together.
//
// Provenance: the signatures (Signatures.hpp) and the offsets below were made and checked against builds of
// the game that come with symbols, see kVerifiedBuildIds: every offset was read from the game code that uses
// the field, in each of them. The LeviLamina headers cannot be used for the offsets: those describe the MSVC
// layout of the Windows build, while Android is libc++ / Itanium ABI. Each offset says what it is, named
// after the LeviLamina (Windows) equivalent where src/levilamina uses the same member.
//
// What fails closed and what does not:
//  - Functions: every signature must resolve (runtime/Image.cpp), otherwise no hook is installed at all.
//    Nothing is called through an assumed vtable slot.
//  - Offsets marked "Layout" below: the game code that reads them must be present with exactly these offsets
//    (Signatures.hpp, Layout), otherwise nothing is hooked either. That covers everything that has moved
//    between game versions so far, and the hand-walked component lookup. 1.26.70 is refused that way: its
//    Actor, camera component and ClientInstance are laid out differently.
//  - The other offsets (ActorContext, ControlSize, GuiValidity) and the gamepad event: nothing proves them at
//    runtime. They are the same in the verified builds and in 1.26.70. The two places that *write* into game
//    memory (camera orientation, cursor control size) check that the old value looks like what they expect
//    and leave it alone otherwise. Reads are bounds- and null-checked where the structure allows it.

#include "Signatures.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dabr::build {

/// GNU build ids (lowercase hex, as `readelf -n` prints them) of the libminecraftpe.so builds the signatures
/// and offsets were checked against. The id of the running game is written to logcat on load ("DoABarrelRoll").
inline constexpr std::array<std::string_view, 2> kVerifiedBuildIds{
    "13ec1ed4000326bbfbedcb0db2b6e83864b2e15f", // 1.26.60.29
    "9e27f8a429ab767e649c8b8adfa49f0adc5ca6e0", // 1.26.63.1
};
/// Whether to refuse every other build before anything is hooked. Off: the other patch releases of 1.26.6x
/// have other ids, and the signatures and layout checks already refuse a build that differs where it matters.
inline constexpr bool kRequireVerifiedBuild = false;

namespace field {
// Actor
inline constexpr std::size_t ActorContext   = 0x8;   // Actor -> EntityContext, embedded
inline constexpr std::size_t ActorDimension = 0x1e8; // Actor -> its dimension (pointer, only compared). Layout
inline constexpr std::size_t ActorLevel     = 0x1f8; // Actor -> its level (pointer, only compared). Layout
inline constexpr std::size_t ActorState     = 0x230; // Actor -> position state (StateVectorComponent*). Layout
inline constexpr std::size_t ActorRotation  = 0x240; // Actor -> rotation (pointer to Vec2: pitch, yaw). Layout
inline constexpr std::size_t Velocity       = 0x18;  // position state -> velocity (Vec3, blocks per tick). Layout

// EntityContext
inline constexpr std::size_t ContextRegistry = 0x8;  // EntityContext -> entt registry*. Layout
inline constexpr std::size_t ContextEntity   = 0x10; // EntityContext -> entity id (uint32). Layout

// Component pool lookup in the entt registry: a hash map from type hash to storage, then the storage's sparse
// set. Walked by hand in game/Game.cpp component().
inline constexpr std::size_t RegistryBuckets     = 0x38; // registry -> buckets (uint64 node indices): begin. Layout
inline constexpr std::size_t RegistryBucketsEnd  = 0x40; //                           end
inline constexpr std::size_t RegistryNodes       = 0x50; // registry -> node array: begin. Layout
inline constexpr std::size_t RegistryNodesEnd    = 0x58; //                         end
inline constexpr std::size_t RegistryNodeStride  = 0x20; // sizeof(node); node + 0 is the next index. Layout
inline constexpr std::size_t RegistryNodeKey     = 0x8;  // node -> type hash (uint32). Layout
inline constexpr std::size_t RegistryNodeStorage = 0x10; // node -> storage*. Layout
inline constexpr std::size_t StorageSparse       = 0x8;  // storage -> sparse pages: begin. Layout
inline constexpr std::size_t StorageSparseEnd    = 0x10; //                         end
inline constexpr std::size_t StoragePages        = 0x50; // storage -> payload pages: begin. Layout

// MoveInputComponent (looked up through the registry by type hash)
inline constexpr std::size_t MoveInputSize  = 0x64; // sizeof(MoveInputComponent), the payload stride. Layout
inline constexpr std::size_t MoveInputFlags = 0x60; // input flag bits (uint16), bit 4 = jump held. Layout

// Camera and UI
inline constexpr std::size_t CameraOrientation = 0x28;  // CameraComponent -> orientation quaternion (x, y, z, w). Layout
inline constexpr std::size_t ControlSize       = 0x40;  // UIControl -> mSize (Vec2), the HUD cursor's owner
inline constexpr std::size_t ClientGuiData     = 0x668; // ClientInstance -> GuiData*. Layout
// GuiData -> the control block of its non-owner references. The first byte of that block is the "still valid"
// flag, the one ClientInstance::getGuiData() checks before it hands the GuiData out.
inline constexpr std::size_t GuiValidity       = 0x30;
} // namespace field

/// Values in the events GameController::getNextEvent returns (GamepadEvent in Native.hpp), as the game's
/// Android controller handler produces them: it feeds the left stick as 0 and the right stick as 1, and maps
/// the L1 and R1 key codes to buttons 10 and 11.
namespace pad {
inline constexpr int EventButton = 0, EventStick = 1, EventConnection = 5; // GamepadEvent::type
inline constexpr int RightStick    = 1;
inline constexpr int StickReleased = 2;  // stick state: back in the centre
inline constexpr int ButtonDown    = 1;  // button state
inline constexpr int LeftShoulder  = 10; // L1
inline constexpr int RightShoulder = 11; // R1
} // namespace pad

/// Layout of pl::mod::ModContext in the launcher's libpreloader.so (LiteLDev/preloader-android,
/// include/pl/Mod.hpp): { JavaVM*, ModInfo { std::string id, ..., std::filesystem::path modRootPath } }.
namespace preloader {
inline constexpr std::size_t ContextId   = 0x8;  // ModContext::mInfo.id
inline constexpr std::size_t ContextRoot = 0xe0; // ModContext::mInfo.modRootPath
} // namespace preloader

} // namespace dabr::build

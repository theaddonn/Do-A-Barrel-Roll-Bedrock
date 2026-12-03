#pragma once

// Everything in here is tied to one build of libminecraftpe.so (arm64-v8a).
//
// Target build: Minecraft 1.26.52, the version resources/android/manifest.json pins. The launcher only offers
// the mod for game versions listed there, so bump both together.
//
// Provenance: the signatures (Signatures.hpp) are IDA byte signatures and the offsets below were read from the
// disassembly of that build by the author of the Android port (RadiantByte). The LeviLamina headers cannot be
// used for them: those describe the MSVC layout of the Windows build, while Android is libc++ / Itanium ABI.
// The build id of the library they were taken from was not published, see kSupportedBuildIds. Each entry
// says what it is, named after the LeviLamina (Windows) equivalent where src/levilamina uses the same member,
// so it can be found again: the hooked functions in Signatures.hpp are the ones that read these fields.
//
// What fails closed and what does not:
//  - Signatures: each must match exactly once and resolve to a function entry (runtime/Image.cpp), otherwise
//    no hook is installed at all.
//  - Offsets and vtable slots: nothing proves them at runtime. The two places that *write* into game memory
//    (camera orientation, cursor control size) check that the old value looks like what they expect and
//    leave it alone otherwise. Reads are bounds- and null-checked where the structure allows it.
//  - kSupportedBuildIds: once filled in, a different libminecraftpe.so is refused before anything is hooked.

#include "Signatures.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dabr::build {

/// GNU build ids (lowercase hex, as `readelf -n` prints them) of the libminecraftpe.so builds the offsets
/// below were verified against. The id of the running game is written to logcat on load ("DoABarrelRoll").
/// Empty means "not pinned yet": any build whose signatures match is accepted.
inline constexpr std::array<std::string_view, 0> kSupportedBuildIds{};

namespace field {
// Actor
inline constexpr std::size_t ActorContext   = 0x8;   // Actor -> EntityContext, embedded
inline constexpr std::size_t ActorDimension = 0x1c0; // Actor -> its dimension (pointer, only compared)
inline constexpr std::size_t ActorLevel     = 0x1d0; // Actor -> its level (pointer, only compared)
inline constexpr std::size_t ActorState     = 0x208; // Actor -> pointer to position state (StateVectorComponent)
inline constexpr std::size_t ActorRotation  = 0x218; // Actor -> pointer to rotation (Vec2: pitch, yaw)
inline constexpr std::size_t Velocity       = 0x18;  // position state -> velocity (Vec3, blocks per tick)

// EntityContext
inline constexpr std::size_t ContextRegistry = 0x8;  // EntityContext -> entt registry*
inline constexpr std::size_t ContextEntity   = 0x10; // EntityContext -> entity id (uint32)

// Component pool lookup in the entt registry: a hash map from type hash to storage, then the storage's sparse
// set. Walked by hand in game/Game.cpp component().
inline constexpr std::size_t RegistryBuckets     = 0x38; // registry -> bucket array: begin (uint64 node indices)
inline constexpr std::size_t RegistryBucketsEnd  = 0x40; //                           end
inline constexpr std::size_t RegistryNodes       = 0x50; // registry -> node array: begin
inline constexpr std::size_t RegistryNodesEnd    = 0x58; //                         end
inline constexpr std::size_t RegistryNodeStride  = 0x20; // sizeof(node); node + 0 is the next index
inline constexpr std::size_t RegistryNodeKey     = 0x8;  // node -> type hash (uint32)
inline constexpr std::size_t RegistryNodeStorage = 0x10; // node -> storage*
inline constexpr std::size_t StorageSparse       = 0x8;  // storage -> sparse pages: begin
inline constexpr std::size_t StorageSparseEnd    = 0x10; //                         end
inline constexpr std::size_t StoragePages        = 0x50; // storage -> payload pages: begin

// MoveInputComponent (looked up through the registry by type hash)
inline constexpr std::size_t MoveInputSize  = 0x64; // sizeof(MoveInputComponent), the payload stride
inline constexpr std::size_t MoveInputFlags = 0x60; // input flag bits (uint16), bit 4 = jump held

// Camera and UI
inline constexpr std::size_t CameraOrientation = 0x28;  // CameraComponent -> orientation quaternion (x, y, z, w)
inline constexpr std::size_t ControlSize       = 0x40;  // UIControl -> mSize (Vec2), the HUD cursor's owner
inline constexpr std::size_t ClientGuiData     = 0x638; // ClientInstance -> GuiData*
inline constexpr std::size_t GuiValidity       = 0x30;  // GuiData -> pointer to a bool that is set while usable
} // namespace field

/// Virtual function slots, counted from the address point of the primary vtable.
namespace slot {
inline constexpr std::size_t LocalPlayer     = 32; // ClientInstance: getLocalPlayer()
inline constexpr std::size_t UiFillRectangle = 16; // MinecraftUIRenderContext: fillRectangle(rect, color, alpha)
inline constexpr std::size_t UiFullClip      = 27; // MinecraftUIRenderContext: returns the full clipping rectangle
} // namespace slot

/// Layout of pl::mod::ModContext in the launcher's libpreloader.so (LiteLDev/preloader-android,
/// include/pl/Mod.hpp): { JavaVM*, ModInfo { std::string id, ..., std::filesystem::path modRootPath } }.
namespace preloader {
inline constexpr std::size_t ContextId   = 0x8;  // ModContext::mInfo.id
inline constexpr std::size_t ContextRoot = 0xe0; // ModContext::mInfo.modRootPath
} // namespace preloader

} // namespace dabr::build

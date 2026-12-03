#pragma once

#include <dabr/Native.hpp>
#include <span>
#include <vector>

namespace dabr {
// The loaded libminecraftpe.so: finds the functions listed in dabr/Signatures.hpp.
//
// Why this is not pl::memory::resolveSignature / resolveVtableFunction from the launcher SDK: those return the
// first match at the address of the pattern. Here most patterns sit in the middle of a function (the prologues
// are too generic to be unique), so the entry has to be looked up, which is done through the unwind table
// (.eh_frame_hdr has one sorted entry per function). On top of that every pattern must match exactly once,
// `bl` targets are followed and cross-checked between functions, and the UI vtable is identified by RTTI name
// and by its slots pointing into code. Any miss fails the whole resolve, so nothing is hooked on a build the
// signatures were not made for.
class Image {
public:
    /// Finds the mapped segments, unwind table and build id. False if the library is not loaded (yet).
    bool locate();
    bool contains(std::uintptr_t, std::size_t, unsigned flags) const;
    /// All or nothing: fills `output` only if every signature, reference and the vtable resolve.
    bool resolve(Targets&);
private:
    std::size_t scan(std::span<const std::int16_t>, std::uintptr_t&) const;
    bool matches(std::uintptr_t, std::span<const std::int16_t>) const;
    std::uintptr_t vtable(std::string_view) const;
    std::uintptr_t functionEntry(std::uintptr_t, std::size_t) const;
    struct Segment { std::uintptr_t begin{}, end{}; unsigned flags{}; };
    std::vector<Segment> segments;
    std::uintptr_t unwindHeader{}, unwindTable{};
    std::uint32_t unwindCount{};
    std::string buildId; // GNU build id as lowercase hex, empty if the library has none
};
}

#pragma once

#include <dabr/Native.hpp>
#include <link.h>
#include <span>
#include <vector>

namespace dabr {
// The loaded libminecraftpe.so: finds the functions listed in dabr/Signatures.hpp.
//
// Why this is not pl::memory::resolveSignature / resolveVtableFunction from the launcher SDK: those return the
// first match of a pattern and take a vtable slot on trust. Here every pattern must match exactly once and at
// the first instruction of a function (checked against the unwind table: .eh_frame_hdr has one sorted entry
// per function). Functions that only differ from their neighbours in what they call are told apart by that
// call, functions too small for a pattern are found through the `bl` that calls them and cross-checked
// between two callers, and the UI vtable is identified by RTTI name and by containing the two functions that
// were resolved for it, so no vtable slot number is assumed. Any miss fails the whole resolve, so nothing is
// hooked on a build the signatures were not made for.
class Image {
public:
    /// Finds the mapped segments, unwind table and build id. False if the library is not loaded (yet).
    bool locate();
    /// The same for a library mapped at `base` with these program headers; what locate() does once it found it.
    bool use(std::uintptr_t base, const ElfW(Phdr)* headers, std::size_t count);
    bool contains(std::uintptr_t, std::size_t, unsigned flags) const;
    /// All or nothing: fills `output` only if every signature, call and the vtable resolve.
    bool resolve(Targets&);
private:
    /// Stores up to found.size() matches; returns their number, or found.size() + 1 if there are more.
    std::size_t scan(std::span<const std::int16_t>, std::span<std::uintptr_t> found) const;
    bool matches(std::uintptr_t, std::span<const std::int16_t>) const;
    /// The vtable of the class with this RTTI name that contains both functions, 0 if there is not exactly one.
    std::uintptr_t vtable(std::string_view, std::uintptr_t first, std::uintptr_t second) const;
    /// Entry of the function containing [address, address + length), 0 if that is not inside one function.
    std::uintptr_t functionEntry(std::uintptr_t, std::size_t) const;
    /// Where the function starting at `entry` ends, capped at 4096 bytes.
    std::uintptr_t functionEnd(std::uintptr_t entry) const;
    /// The function the `bl` at this address calls, looking through linker thunks. 0 if it is not a `bl`.
    std::uintptr_t callTarget(std::uintptr_t) const;
    /// Whether the function starting at `entry` has a `bl` to `callee`.
    bool calls(std::uintptr_t entry, std::uintptr_t callee) const;
    struct Segment { std::uintptr_t begin{}, end{}; unsigned flags{}; };
    std::vector<Segment> segments;
    std::uintptr_t unwindHeader{}, unwindTable{};
    std::uint32_t unwindCount{};
    std::string buildId; // GNU build id as lowercase hex, empty if the library has none
};
}

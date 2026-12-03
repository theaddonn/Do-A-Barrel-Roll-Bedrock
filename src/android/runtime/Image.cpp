#include "Image.hpp"
#include "Log.hpp"
#include <algorithm>
#include <cstring>
#include <elf.h>
#include <link.h>
#include <type_traits>

namespace dabr {
namespace {
std::vector<std::int16_t> bytePattern(std::string_view text) {
    std::vector<std::int16_t> result;
    const auto hex = [](char value) -> int {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        return -1;
    };
    std::size_t position = 0;
    while (position < text.size()) {
        position = text.find_first_not_of(" \t\r\n", position);
        if (position == text.npos) break;
        auto end = text.find_first_of(" \t\r\n", position);
        if (end == text.npos) end = text.size();
        const auto token = text.substr(position, end - position);
        if (token == "?" || token == "??") result.push_back(-1);
        else {
            if (token.size() != 2 || hex(token[0]) < 0 || hex(token[1]) < 0) return {};
            result.push_back(static_cast<std::int16_t>(hex(token[0]) * 16 + hex(token[1])));
        }
        if (result.size() > 4096) return {};
        position = end;
    }
    return result;
}
// PT_NOTE: a sequence of { namesz, descsz, type, name, desc }, name and desc padded to 4 bytes.
std::string gnuBuildId(const std::uint8_t* note, std::size_t size) {
    while (size >= 12) {
        const auto nameSize = read<std::uint32_t>(note), descSize = read<std::uint32_t>(note, 4), type = read<std::uint32_t>(note, 8);
        const std::size_t name = 12, desc = name + ((static_cast<std::size_t>(nameSize) + 3) & ~std::size_t(3));
        const std::size_t next = desc + ((static_cast<std::size_t>(descSize) + 3) & ~std::size_t(3));
        if (nameSize > size || descSize > size || next > size) break;
        if (type == NT_GNU_BUILD_ID && nameSize == 4 && !std::memcmp(note + name, "GNU", 4)) {
            static constexpr char digits[] = "0123456789abcdef";
            std::string result;
            for (std::size_t index = 0; index < descSize; ++index) {
                result += digits[note[desc + index] >> 4];
                result += digits[note[desc + index] & 15];
            }
            return result;
        }
        note += next;
        size -= next;
    }
    return {};
}
}
bool Image::locate() {
    segments.clear();
    dl_iterate_phdr([](dl_phdr_info* info, std::size_t, void* argument) {
        std::string_view name(info->dlpi_name ? info->dlpi_name : "");
        name.remove_prefix(name.find_last_of('/') == name.npos ? 0 : name.find_last_of('/') + 1);
        if (name != "libminecraftpe.so") return 0;
        static_cast<Image*>(argument)->use(info->dlpi_addr, info->dlpi_phdr, info->dlpi_phnum);
        return 1;
    }, this);
    return !segments.empty();
}

bool Image::use(std::uintptr_t base, const ElfW(Phdr)* headers, std::size_t count) {
    segments.clear();
    buildId.clear();
    unwindHeader = unwindTable = unwindCount = 0;
    for (std::size_t index = 0; index < count; ++index) {
        const auto& header = headers[index];
        if (header.p_type == PT_GNU_EH_FRAME) unwindHeader = base + header.p_vaddr;
        if (header.p_type == PT_NOTE && buildId.empty())
            buildId = gnuBuildId(reinterpret_cast<const std::uint8_t*>(base + header.p_vaddr), header.p_memsz);
        if (header.p_type != PT_LOAD || !(header.p_flags & PF_R)) continue;
        const auto begin = base + header.p_vaddr;
        if (header.p_memsz && begin + header.p_memsz > begin)
            segments.push_back({begin, begin + header.p_memsz, header.p_flags});
    }
    if (unwindHeader && contains(unwindHeader, 12, PF_R) &&
        read<std::uint32_t>(reinterpret_cast<const void*>(unwindHeader)) == 0x3b031b01u) {
        const auto entries = read<std::uint32_t>(reinterpret_cast<const void*>(unwindHeader + 8));
        if (entries && entries <= 0x1000000 && contains(unwindHeader + 12, static_cast<std::size_t>(entries) * 8, PF_R)) {
            unwindTable = unwindHeader + 12;
            unwindCount = entries;
        }
    }
    return !segments.empty();
}

bool Image::contains(std::uintptr_t address, std::size_t bytes, unsigned flags) const {
    for (const auto& segment : segments)
        if ((segment.flags & flags) == flags && address >= segment.begin &&
            address <= segment.end && bytes <= segment.end - address) return true;
    return false;
}

bool Image::matches(std::uintptr_t address, std::span<const std::int16_t> pattern) const {
    if ((address & 3) || !contains(address, pattern.size(), PF_R | PF_X)) return false;
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(address);
    for (std::size_t index = 0; index < pattern.size(); ++index)
        if (pattern[index] >= 0 && bytes[index] != pattern[index]) return false;
    return true;
}

std::uintptr_t Image::functionEntry(std::uintptr_t anchor, std::size_t length) const {
    if (!unwindTable || !unwindCount || !contains(anchor, length, PF_R | PF_X)) return 0;
    const auto entry = [&](std::size_t index) {
        return static_cast<std::uintptr_t>(static_cast<std::intptr_t>(unwindHeader) +
            read<std::int32_t>(reinterpret_cast<const void*>(unwindTable + index * 8)));
    };
    std::size_t first = 0, last = unwindCount;
    while (first < last) {
        const auto middle = first + (last - first) / 2;
        if (entry(middle) <= anchor) first = middle + 1;
        else last = middle;
    }
    if (!first) return 0;
    const auto begin = entry(first - 1);
    if (!contains(begin, 4, PF_R | PF_X) || anchor - begin > 4096) return 0;
    if (first < unwindCount && anchor + length > entry(first)) return 0;
    return begin;
}

std::uintptr_t Image::functionEnd(std::uintptr_t entry) const {
    if (!unwindTable || !unwindCount) return 0;
    std::size_t first = 0, last = unwindCount;
    while (first < last) {
        const auto middle = first + (last - first) / 2;
        const auto start = static_cast<std::uintptr_t>(static_cast<std::intptr_t>(unwindHeader) +
            read<std::int32_t>(reinterpret_cast<const void*>(unwindTable + middle * 8)));
        if (start <= entry) first = middle + 1;
        else last = middle;
    }
    // The next function's entry, at most 4096 bytes on: enough for looking through one small function.
    const auto limit = entry + 4096;
    if (first >= unwindCount) return limit;
    const auto next = static_cast<std::uintptr_t>(static_cast<std::intptr_t>(unwindHeader) +
        read<std::int32_t>(reinterpret_cast<const void*>(unwindTable + first * 8)));
    return next < limit ? next : limit;
}

std::uintptr_t Image::callTarget(std::uintptr_t call) const {
    const auto word = [&](std::uintptr_t address) -> std::uint32_t {
        return contains(address, 4, PF_R | PF_X) ? read<std::uint32_t>(reinterpret_cast<const void*>(address)) : 0;
    };
    const auto branch = [](std::uintptr_t from, std::uint32_t instruction) {
        std::int64_t displacement = instruction & 0x03ffffffu;
        if (displacement & 0x02000000) displacement -= 0x04000000;
        return static_cast<std::uintptr_t>(static_cast<std::int64_t>(from) + displacement * 4);
    };
    const auto first = word(call);
    if ((first & 0xfc000000u) != 0x94000000u) return 0; // not a bl
    auto target = branch(call, first);
    // Far functions are reached through a linker thunk: `b target`, or
    // `adrp x16, page; add x16, x16, #offset; br x16`. The function is what counts, so look through them.
    // A thunk is not a function of its own in the unwind table; a real function that starts with a branch is.
    for (int hop = 0; hop < 2 && functionEntry(target, 4) != target; ++hop) {
        const auto head = word(target);
        if ((head & 0xfc000000u) == 0x14000000u) { target = branch(target, head); continue; }
        const auto add = word(target + 4);
        if ((head & 0x9f00001fu) != 0x90000010u || (add & 0xffc003ffu) != 0x91000210u || word(target + 8) != 0xd61f0200u) break;
        std::int64_t page = (((head >> 5) & 0x7ffffu) << 2) | ((head >> 29) & 3u);
        if (page & 0x100000) page -= 0x200000;
        target = static_cast<std::uintptr_t>(static_cast<std::int64_t>(target & ~std::uintptr_t(0xfff)) + page * 4096) + ((add >> 10) & 0xfffu);
    }
    return contains(target, 4, PF_R | PF_X) ? target : 0;
}

bool Image::calls(std::uintptr_t entry, std::uintptr_t callee) const {
    const auto end = functionEnd(entry);
    if (!callee || !end || !contains(entry, end - entry, PF_R | PF_X)) return false;
    for (auto address = entry; address < end; address += 4)
        if (callTarget(address) == callee) return true;
    return false;
}

std::size_t Image::scan(std::span<const std::int16_t> pattern, std::span<std::uintptr_t> found) const {
    std::size_t anchorStart = 0, anchorLength = 0, start = 0;
    for (std::size_t index = 0; index <= pattern.size(); ++index) {
        if (index < pattern.size() && pattern[index] >= 0) continue;
        if (index - start > anchorLength) { anchorStart = start; anchorLength = index - start; }
        start = index + 1;
    }
    if (!anchorLength) return 0;
    std::vector<std::uint8_t> anchor;
    for (std::size_t index = 0; index < anchorLength; ++index) anchor.push_back(static_cast<std::uint8_t>(pattern[anchorStart + index]));
    std::size_t count = 0;
    for (const auto& segment : segments) {
        if (!(segment.flags & PF_X) || segment.end - segment.begin < pattern.size()) continue;
        auto cursor = segment.begin + anchorStart;
        const auto last = segment.end - pattern.size() + anchorStart;
        while (cursor <= last) {
            // The longest run of fixed bytes is searched for; only where it is found is the pattern compared.
            const auto* hit = static_cast<const std::uint8_t*>(memmem(reinterpret_cast<const void*>(cursor), last - cursor + anchor.size(), anchor.data(), anchor.size()));
            if (!hit) break;
            const auto position = reinterpret_cast<std::uintptr_t>(hit);
            const auto candidate = position - anchorStart;
            if (!(candidate & 3) && matches(candidate, pattern)) {
                if (count == found.size()) return count + 1; // more than the caller has room for
                found[count++] = candidate;
            }
            cursor = position + 1;
        }
    }
    return count;
}

std::uintptr_t Image::vtable(std::string_view name, std::uintptr_t first, std::uintptr_t second) const {
    std::vector<std::uintptr_t> names, types;
    for (const auto& segment : segments) {
        if (segment.end - segment.begin < name.size() + 1) continue;
        auto cursor = segment.begin;
        const auto last = segment.end - name.size() - 1;
        while (cursor <= last) {
            const auto* found = static_cast<const char*>(std::memchr(reinterpret_cast<const void*>(cursor), name.front(), last - cursor + 1));
            if (!found) break;
            const auto address = reinterpret_cast<std::uintptr_t>(found);
            if (!std::memcmp(found, name.data(), name.size()) && found[name.size()] == 0) names.push_back(address);
            cursor = address + 1;
        }
    }
    if (names.empty()) return 0;
    for (const auto& segment : segments) {
        if (segment.flags & PF_X || segment.end - segment.begin < 16) continue;
        for (auto address = (segment.begin + 7) & ~std::uintptr_t(7); address <= segment.end - 8; address += 8) {
            const auto value = read<std::uintptr_t>(reinterpret_cast<const void*>(address));
            if (std::find(names.begin(), names.end(), value) != names.end() && contains(address - 8, 16, PF_R)) types.push_back(address - 8);
        }
    }
    if (types.empty()) return 0;
    std::uintptr_t result = 0;
    for (const auto& segment : segments) {
        if (segment.flags & PF_X || segment.end - segment.begin < 16) continue;
        for (auto address = (segment.begin + 7) & ~std::uintptr_t(7); address <= segment.end - 8; address += 8) {
            const auto value = read<std::uintptr_t>(reinterpret_cast<const void*>(address));
            if (std::find(types.begin(), types.end(), value) == types.end() || !contains(address - 8, 16, PF_R) || read<std::uintptr_t>(reinterpret_cast<const void*>(address - 8))) continue;
            // The class's own vtable is the one that has both of its functions in it. Where they sit is looked
            // up instead of assumed: virtual functions are added and removed between game versions.
            const auto table = address + 8;
            bool hasFirst = false, hasSecond = false;
            for (std::size_t slot = 0; slot < 96 && contains(table + slot * 8, 8, PF_R); ++slot) {
                const auto entry = read<std::uintptr_t>(reinterpret_cast<const void*>(table + slot * 8));
                hasFirst |= entry == first;
                hasSecond |= entry == second;
            }
            if (!hasFirst || !hasSecond) continue;
            if (result && result != table) return 0;
            result = table;
        }
    }
    return result;
}

bool Image::resolve(Targets& output) {
    const bool verified = std::find(build::kVerifiedBuildIds.begin(), build::kVerifiedBuildIds.end(), buildId) != build::kVerifiedBuildIds.end();
    DABR_LOG(INFO, "libminecraftpe.so build id: %s (%s)", buildId.empty() ? "none" : buildId.c_str(),
        verified ? "a build the mod was checked against" : "not a build the mod was checked against, the signature and layout checks decide");
    if (build::kRequireVerifiedBuild && !verified) {
        DABR_LOG(ERROR, "This build of the game is not one the mod was made for");
        return false;
    }
    if (!unwindTable) { DABR_LOG(ERROR, "libminecraftpe.so has no unwind table"); return false; }
    const auto name = [](build::Symbol id) { return build::SymbolNames[static_cast<std::size_t>(id)].data(); };
    std::array<std::uintptr_t, static_cast<std::size_t>(build::Symbol::Count)> addresses{};
    const auto at = [&](build::Symbol id) -> std::uintptr_t& { return addresses[static_cast<std::size_t>(id)]; };
    for (const auto& spec : build::Code) {
        const auto pattern = bytePattern(spec.pattern);
        if (pattern.empty()) { DABR_LOG(ERROR, "Signature %s is malformed", name(spec.id)); return false; }
        const bool unique = spec.calls == build::Symbol::Count;
        std::array<std::uintptr_t, 8> found{};
        const auto count = scan(pattern, std::span(found).first(unique ? 1 : found.size()));
        if (!count) { DABR_LOG(ERROR, "Signature %s was not found", name(spec.id)); return false; }
        if (count > (unique ? 1 : found.size())) { DABR_LOG(ERROR, "Signature %s matches too often", name(spec.id)); return false; }
        std::uintptr_t entry = 0;
        for (std::size_t index = 0; index < count; ++index) {
            const auto match = found[index];
            // Patterns start at the first instruction of their function.
            if (functionEntry(match, pattern.size()) != match) continue;
            if (!unique && !calls(match, at(spec.calls))) continue;
            if (entry) { DABR_LOG(ERROR, "Signature %s is ambiguous", name(spec.id)); return false; }
            entry = match;
        }
        if (!entry) {
            if (unique) DABR_LOG(ERROR, "Signature %s is not at the start of a function", name(spec.id));
            else DABR_LOG(ERROR, "No match of signature %s calls %s", name(spec.id), name(spec.calls));
            return false;
        }
        at(spec.id) = entry;
    }
    for (const auto& spec : build::Calls) {
        const auto source = at(spec.source);
        const auto target = source ? callTarget(source + spec.offset) : 0;
        if (!target || functionEntry(target, 4) != target) {
            DABR_LOG(ERROR, "%s does not call a function where %s is expected", name(spec.source), name(spec.id));
            return false;
        }
        if (!at(spec.id)) at(spec.id) = target;
        else if (at(spec.id) != target) {
            DABR_LOG(ERROR, "%s does not call %s where expected", name(spec.source), name(spec.id));
            return false;
        }
    }
    for (std::size_t index = 0; index < addresses.size(); ++index)
        if (!addresses[index]) { DABR_LOG(ERROR, "%s was not resolved", build::SymbolNames[index].data()); return false; }
    // The functions are there. Is the data where Build.hpp says? The game's own code that reads those fields
    // has the offsets in its instructions, so it is only found if they are the same.
    for (const auto& spec : build::Layout) {
        const auto pattern = bytePattern(spec.pattern);
        std::array<std::uintptr_t, 8> found{};
        const auto count = pattern.empty() ? 0 : scan(pattern, found);
        // Some of this code exists many times over (once per template argument); the first few are looked at.
        bool present = count >= 1;
        for (std::size_t index = 0; present && index < count && index < found.size(); ++index)
            present = functionEntry(found[index], pattern.size()) == found[index];
        if (!present) {
            DABR_LOG(ERROR, "%s is not what it is in the supported game versions: %s would be read from the wrong place",
                spec.function.data(), spec.proves.data());
            return false;
        }
    }
    const auto table = vtable("24MinecraftUIRenderContext", at(build::Symbol::UiFill), at(build::Symbol::UiClip));
    if (!table) { DABR_LOG(ERROR, "The UI render context vtable was not found"); return false; }
    Targets result;
    const auto set = [&](auto& member, build::Symbol id) { member = reinterpret_cast<std::remove_reference_t<decltype(member)>>(at(id)); };
    set(result.actionBar, build::Symbol::ActionBar);
    set(result.update, build::Symbol::Update);
    set(result.tick, build::Symbol::Tick);
    set(result.applyTurn, build::Symbol::ApplyTurn);
    set(result.localTurn, build::Symbol::LocalTurn);
    set(result.localPlayer, build::Symbol::LocalPlayer);
    set(result.setupCamera, build::Symbol::SetupCamera);
    set(result.cameraComponent, build::Symbol::CameraComponent);
    set(result.renderPrep, build::Symbol::RenderPrep);
    set(result.render, build::Symbol::Render);
    set(result.tryGlide, build::Symbol::TryGlide);
    set(result.modelRotation, build::Symbol::ModelRotation);
    set(result.gamepad, build::Symbol::Gamepad);
    set(result.uiRender, build::Symbol::UiRender);
    set(result.uiFill, build::Symbol::UiFill);
    set(result.uiClip, build::Symbol::UiClip);
    set(result.cursor, build::Symbol::Cursor);
    set(result.onGround, build::Symbol::OnGround);
    set(result.inWater, build::Symbol::InWater);
    set(result.isGliding, build::Symbol::IsGliding);
    set(result.fallFlyTicks, build::Symbol::FallFlyTicks);
    result.uiVtable = reinterpret_cast<void**>(table);
    output = result;
    return true;
}
}

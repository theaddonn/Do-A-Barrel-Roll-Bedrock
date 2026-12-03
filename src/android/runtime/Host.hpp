#pragma once

#include <dabr/Native.hpp>
#include <vector>

namespace dabr {
/// The launcher's hook API (pl::memory::hook in libpreloader.so), and the hooks installed through it.
///
/// There is deliberately no way to remove a hook again. pl::memory::unhook frees the trampoline our hook calls
/// into, and the game may be inside that hook on another thread at that moment. Since the library is never
/// unmapped (Input.cpp pins it) and the launcher only unloads mods when the game shuts down, a hook that the
/// Runtime has switched to pass-through is both safe and enough.
class Host {
public:
    bool connect();
    /// Installs a hook once; asking again for the same pair is a no-op that succeeds.
    bool install(void* target, void* replacement, void** continuation);
private:
    using Hook = int (*)(void*, void*, void**, int);
    struct Entry { void* target; void* replacement; };
    void* handle{};
    Hook hook{};
    std::vector<Entry> entries;
};
}

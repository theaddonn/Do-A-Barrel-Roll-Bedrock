#include "Host.hpp"
#include <dlfcn.h>

namespace dabr {
bool Host::connect() {
    if (hook) return true;
    handle = dlopen("libpreloader.so", RTLD_NOW | RTLD_NOLOAD);
    if (!handle) return false;
    hook = reinterpret_cast<Hook>(dlsym(handle, "_ZN2pl6memory4hookEPvS1_PS1_NS0_12HookPriorityE"));
    if (hook) return true;
    dlclose(handle);
    handle = nullptr;
    return false;
}

bool Host::install(void* target, void* replacement, void** continuation) {
    if (!target || !replacement || !continuation || !hook) return false;
    for (const auto& entry : entries)
        if (entry.target == target && entry.replacement == replacement) return true;
    if (hook(target, replacement, continuation, 200) != 0) return false; // 200: pl::memory::HookPriority::Normal
    entries.push_back({target, replacement});
    return true;
}
}

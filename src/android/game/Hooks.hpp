#pragma once

#include "runtime/Host.hpp"
namespace dabr {
bool installGameHooks(Host&, const Targets&);
/// Puts back the camera orientation this thread replaced for the current frame, if any.
void restoreCamera();
void clearHud();
}

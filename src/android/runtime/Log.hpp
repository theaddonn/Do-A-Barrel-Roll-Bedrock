#pragma once

#include <android/log.h>

// logcat, tag "DoABarrelRoll". Only for load/unload and failures: never log from a per-frame path.
#define DABR_LOG(level, ...) __android_log_print(ANDROID_LOG_##level, "DoABarrelRoll", __VA_ARGS__)

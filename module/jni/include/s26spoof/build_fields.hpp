#pragma once

#include <stdint.h>
#include <jni.h>

namespace s26spoof {

struct BuildWriteResult {
    uint8_t attempted;
    uint8_t succeeded;
    bool exception_cleared;
};

BuildWriteResult write_build_fields(JNIEnv *environment) noexcept;

}  // namespace s26spoof

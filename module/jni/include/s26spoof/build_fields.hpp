#pragma once

#include <cstdint>
#include <jni.h>

namespace s26spoof {

struct BuildWriteResult {
    std::uint8_t attempted;
    std::uint8_t succeeded;
    bool exception_cleared;
};

BuildWriteResult write_build_fields(JNIEnv *environment) noexcept;

}  // namespace s26spoof

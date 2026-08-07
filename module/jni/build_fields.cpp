#include "s26spoof/build_fields.hpp"

#include "s26spoof/identity.hpp"

namespace s26spoof {
namespace {

bool clear_pending_exception(JNIEnv *environment) noexcept {
    if (!environment->ExceptionCheck()) return false;
    environment->ExceptionClear();
    return true;
}

}  // namespace

BuildWriteResult write_build_fields(JNIEnv *environment) noexcept {
    BuildWriteResult result{};
    if (environment == nullptr) return result;
    if (environment->ExceptionCheck()) return result;

    jclass build_class = environment->FindClass("android/os/Build");
    if (clear_pending_exception(environment) || build_class == nullptr) {
        result.exception_cleared = true;
        return result;
    }

    for (const BuildField &field : kBuildFields) {
        ++result.attempted;
        jfieldID field_id = environment->GetStaticFieldID(
            build_class, field.name, "Ljava/lang/String;");
        if (clear_pending_exception(environment) || field_id == nullptr) {
            result.exception_cleared = true;
            continue;
        }

        jstring value = environment->NewStringUTF(field.value);
        if (clear_pending_exception(environment) || value == nullptr) {
            result.exception_cleared = true;
            continue;
        }

        environment->SetStaticObjectField(build_class, field_id, value);
        const bool write_failed = clear_pending_exception(environment);
        environment->DeleteLocalRef(value);
        if (write_failed) {
            result.exception_cleared = true;
            continue;
        }
        ++result.succeeded;
    }

    environment->DeleteLocalRef(build_class);
    return result;
}

}  // namespace s26spoof

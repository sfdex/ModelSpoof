#include <android/log.h>
#include <stddef.h>
#include <stdio.h>

#include "s26spoof/build_fields.hpp"
#include "s26spoof/lifecycle.hpp"
#include "s26spoof/maps.hpp"
#include "s26spoof/property_hooks.hpp"
#include "zygisk.hpp"

namespace {

constexpr char kLogTag[] = "S26Spoof";
constexpr size_t kMaximumMappedFiles = 512;

bool clear_module_exception(JNIEnv *environment) {
    if (environment == nullptr || !environment->ExceptionCheck()) return false;
    environment->ExceptionClear();
    return true;
}

bool install_java_property_hook(zygisk::Api *api, JNIEnv *environment) {
    if (api == nullptr || environment == nullptr) return false;
    JNINativeMethod methods[] = {
        {"native_get", "(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",
         reinterpret_cast<void *>(s26spoof::hooked_java_property_get)},
    };
    api->hookJniNativeMethods(environment, "android/os/SystemProperties", methods, 1);
    if (methods[0].fnPtr == nullptr) return false;
    s26spoof::set_original_java_property_get(
        reinterpret_cast<s26spoof::JavaPropertyGetFn>(methods[0].fnPtr));
    return true;
}

bool install_native_property_hooks(zygisk::Api *api) {
    if (api == nullptr) return false;
    FILE *maps_file = fopen("/proc/self/maps", "r");
    if (maps_file == nullptr) return false;

    s26spoof::MapIdentity mapped_files[kMaximumMappedFiles] = {};
    size_t mapped_file_count = 0;
    char line[1024] = {};
    while (fgets(line, sizeof(line), maps_file) != nullptr) {
        s26spoof::MapIdentity identity{};
        if (!s26spoof::parse_map_identity(line, &identity) || !identity.executable) {
            continue;
        }
        s26spoof::remember_unique_map(identity, mapped_files, &mapped_file_count,
                                     kMaximumMappedFiles);
    }
    fclose(maps_file);
    if (mapped_file_count == 0) return false;

    void *property_get_originals[kMaximumMappedFiles] = {};
    void *property_read_originals[kMaximumMappedFiles] = {};
    for (size_t index = 0; index < mapped_file_count; ++index) {
        const s26spoof::MapIdentity &identity = mapped_files[index];
        api->pltHookRegister(
            identity.device, identity.inode, "__system_property_get",
            reinterpret_cast<void *>(s26spoof::hooked_property_get),
            &property_get_originals[index]);
        api->pltHookRegister(
            identity.device, identity.inode, "__system_property_read_callback",
            reinterpret_cast<void *>(s26spoof::hooked_property_read_callback),
            &property_read_originals[index]);
    }
    if (!api->pltHookCommit()) return false;

    bool installed = false;
    for (size_t index = 0; index < mapped_file_count; ++index) {
        if (property_get_originals[index] != nullptr) {
            s26spoof::set_original_property_get(
                reinterpret_cast<s26spoof::PropertyGetFn>(property_get_originals[index]));
            installed = true;
            break;
        }
    }
    for (size_t index = 0; index < mapped_file_count; ++index) {
        if (property_read_originals[index] != nullptr) {
            s26spoof::set_original_property_read_callback(
                reinterpret_cast<s26spoof::PropertyReadCallbackFn>(
                    property_read_originals[index]));
            installed = true;
            break;
        }
    }
    return installed;
}

class S26SpoofModule final : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api *api, JNIEnv *environment) override {
        api_ = api;
        environment_ = environment;
    }

    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        actions_ = s26spoof::lifecycle_actions_for_process(nullptr);
        const jstring process_name = args == nullptr ? nullptr : args->nice_name;
        if (environment_ != nullptr && process_name != nullptr) {
            const char *process_chars =
                environment_->GetStringUTFChars(process_name, nullptr);
            if (!environment_->ExceptionCheck() && process_chars != nullptr) {
                actions_ = s26spoof::lifecycle_actions_for_process(process_chars);
            }
            if (process_chars != nullptr) {
                environment_->ReleaseStringUTFChars(process_name, process_chars);
            }
            clear_module_exception(environment_);
        }

        if (actions_.unload_library) {
            if (api_ != nullptr) api_->setOption(zygisk::DLCLOSE_MODULE_LIBRARY);
            return;
        }
        if (actions_.install_java_hook) {
            java_hooked_ = install_java_property_hook(api_, environment_);
        }
        if (actions_.install_native_hooks) {
            native_hooked_ = install_native_property_hooks(api_);
        }
    }

    void postAppSpecialize(const zygisk::AppSpecializeArgs *) override {
        if (!actions_.write_build_fields) return;
        const s26spoof::BuildWriteResult result =
            s26spoof::write_build_fields(environment_);
        __android_log_print(
            ANDROID_LOG_INFO, kLogTag,
            "target=1 java=%d native=%d fields=%u/%u model=%s product=%s",
            java_hooked_ ? 1 : 0, native_hooked_ ? 1 : 0,
            static_cast<unsigned int>(result.succeeded),
            static_cast<unsigned int>(result.attempted), "SM-S9480",
            "s26ultrachn");
    }

private:
    zygisk::Api *api_ = nullptr;
    JNIEnv *environment_ = nullptr;
    s26spoof::LifecycleActions actions_{};
    bool java_hooked_ = false;
    bool native_hooked_ = false;
};

}  // namespace

REGISTER_ZYGISK_MODULE(S26SpoofModule)

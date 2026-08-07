#include "s26spoof/property_hooks.hpp"

#include "s26spoof/core.hpp"

namespace s26spoof {
namespace {

PropertyGetFn original_property_get = nullptr;
PropertyReadCallbackFn original_property_read_callback = nullptr;

struct CallbackContext {
    PropertyReadCallback callback;
    void *cookie;
};

void override_read_callback(void *raw_context, const char *name, const char *value,
                            std::uint32_t serial) {
    auto *context = static_cast<CallbackContext *>(raw_context);
    if (context == nullptr || context->callback == nullptr) return;
    const char *override = find_property_override(name);
    context->callback(context->cookie, name, override == nullptr ? value : override, serial);
}

}  // namespace

void set_original_property_get(PropertyGetFn function) noexcept {
    original_property_get = function;
}

void set_original_property_read_callback(PropertyReadCallbackFn function) noexcept {
    original_property_read_callback = function;
}

int hooked_property_get(const char *key, char *value) noexcept {
    if (value == nullptr) return 0;
    const char *override = find_property_override(key);
    if (override != nullptr) {
        const int copied = copy_property_value(override, value, kPropertyValueCapacity);
        return copied < 0 ? 0 : copied;
    }
    if (original_property_get != nullptr) return original_property_get(key, value);
    value[0] = '\0';
    return 0;
}

void hooked_property_read_callback(const prop_info *info,
                                   PropertyReadCallback callback,
                                   void *cookie) noexcept {
    if (original_property_read_callback == nullptr || callback == nullptr) return;
    CallbackContext context{callback, cookie};
    original_property_read_callback(info, override_read_callback, &context);
}

}  // namespace s26spoof

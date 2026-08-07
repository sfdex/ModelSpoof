#pragma once

#include <cstdint>

#if defined(__ANDROID__)
#include <sys/system_properties.h>
#else
struct prop_info;
#endif

namespace s26spoof {

inline constexpr int kPropertyValueCapacity = 92;

using PropertyGetFn = int (*)(const char *key, char *value);
using PropertyReadCallback =
    void (*)(void *cookie, const char *name, const char *value, std::uint32_t serial);
using PropertyReadCallbackFn =
    void (*)(const prop_info *info, PropertyReadCallback callback, void *cookie);

void set_original_property_get(PropertyGetFn function) noexcept;
void set_original_property_read_callback(PropertyReadCallbackFn function) noexcept;

int hooked_property_get(const char *key, char *value) noexcept;
void hooked_property_read_callback(const prop_info *info,
                                   PropertyReadCallback callback,
                                   void *cookie) noexcept;

}  // namespace s26spoof

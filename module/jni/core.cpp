#include "s26spoof/core.hpp"

#include <cstring>

#include "s26spoof/identity.hpp"

namespace s26spoof {
namespace {

struct PropertyValue {
    const char *suffix;
    const char *value;
};

constexpr const char *kPropertyPrefixes[] = {
    "ro.product.",
    "ro.product.system.",
    "ro.product.vendor.",
    "ro.product.product.",
    "ro.product.odm.",
    "ro.product.system_ext.",
};

constexpr PropertyValue kPropertyValues[] = {
    {"manufacturer", "samsung"},
    {"brand", "samsung"},
    {"model", "SM-S9480"},
    {"device", "s26ultra"},
    {"name", "s26ultrachn"},
};

const char *find_suffix_value(const char *suffix) noexcept {
    for (const PropertyValue &property : kPropertyValues) {
        if (std::strcmp(suffix, property.suffix) == 0) return property.value;
    }
    return nullptr;
}

}  // namespace

bool is_target_process(const char *name) noexcept {
    if (name == nullptr) return false;

    constexpr std::size_t package_length = sizeof(kPackageName) - 1;
    if (std::strcmp(name, kPackageName) == 0) return true;
    return std::strncmp(name, kPackageName, package_length) == 0 &&
           name[package_length] == ':' && name[package_length + 1] != '\0';
}

const char *find_property_override(const char *key) noexcept {
    if (key == nullptr || key[0] == '\0') return nullptr;

    for (const char *prefix : kPropertyPrefixes) {
        const std::size_t prefix_length = std::strlen(prefix);
        if (std::strncmp(key, prefix, prefix_length) != 0) continue;
        const char *value = find_suffix_value(key + prefix_length);
        if (value != nullptr) return value;
    }
    return nullptr;
}

int copy_property_value(const char *value, char *destination,
                        std::size_t capacity) noexcept {
    if (value == nullptr || destination == nullptr || capacity == 0) return -1;

    const std::size_t value_length = std::strlen(value);
    const std::size_t copy_length =
        value_length < capacity - 1 ? value_length : capacity - 1;
    if (copy_length != 0) std::memcpy(destination, value, copy_length);
    destination[copy_length] = '\0';
    return static_cast<int>(copy_length);
}

}  // namespace s26spoof

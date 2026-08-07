#include <cstdint>
#include <cstring>

#include "s26spoof/property_hooks.hpp"
#include "test_support.hpp"

struct prop_info {};

namespace {

using s26spoof::hooked_property_get;
using s26spoof::hooked_property_read_callback;
using s26spoof::set_original_property_get;
using s26spoof::set_original_property_read_callback;

const char *callback_name = nullptr;
const char *callback_value = nullptr;
std::uint32_t callback_serial = 0;

int fake_property_get(const char *, char *value) {
    std::strcpy(value, "15.0");
    return 4;
}

void fake_read_product_brand(const prop_info *,
                             s26spoof::PropertyReadCallback callback,
                             void *cookie) {
    callback(cookie, "ro.product.brand", "realbrand", 73);
}

void fake_read_android_version(const prop_info *,
                               s26spoof::PropertyReadCallback callback,
                               void *cookie) {
    callback(cookie, "ro.build.version.release", "15", 91);
}

void capture_callback(void *, const char *name, const char *value,
                      std::uint32_t serial) {
    callback_name = name;
    callback_value = value;
    callback_serial = serial;
}

void property_get_overrides_only_approved_keys() {
    set_original_property_get(fake_property_get);

    char value[92] = {};
    EXPECT_EQ(hooked_property_get("ro.product.model", value), 8);
    EXPECT_STREQ(value, "SM-S9480");

    std::memset(value, 0, sizeof(value));
    EXPECT_EQ(hooked_property_get("ro.build.version.release", value), 4);
    EXPECT_STREQ(value, "15.0");
}

void uninstalled_wrapper_handles_a_missing_original_safely() {
    set_original_property_get(nullptr);
    char value[92] = {'x', '\0'};
    EXPECT_EQ(hooked_property_get("ro.build.version.release", value), 0);
    EXPECT_STREQ(value, "");
    EXPECT_EQ(hooked_property_get("ro.product.model", nullptr), 0);
}

void read_callback_substitutes_recognized_value_and_preserves_metadata() {
    set_original_property_read_callback(fake_read_product_brand);
    callback_name = nullptr;
    callback_value = nullptr;
    callback_serial = 0;

    prop_info info{};
    hooked_property_read_callback(&info, capture_callback, nullptr);

    EXPECT_STREQ(callback_name, "ro.product.brand");
    EXPECT_STREQ(callback_value, "samsung");
    EXPECT_EQ(callback_serial, static_cast<std::uint32_t>(73));
}

void read_callback_preserves_unrelated_values() {
    set_original_property_read_callback(fake_read_android_version);
    callback_name = nullptr;
    callback_value = nullptr;
    callback_serial = 0;

    prop_info info{};
    hooked_property_read_callback(&info, capture_callback, nullptr);

    EXPECT_STREQ(callback_name, "ro.build.version.release");
    EXPECT_STREQ(callback_value, "15");
    EXPECT_EQ(callback_serial, static_cast<std::uint32_t>(91));
}

void read_callback_handles_missing_functions() {
    prop_info info{};
    set_original_property_read_callback(nullptr);
    hooked_property_read_callback(&info, capture_callback, nullptr);
    set_original_property_read_callback(fake_read_product_brand);
    hooked_property_read_callback(&info, nullptr, nullptr);
    EXPECT_TRUE(true);
}

}  // namespace

int main() {
    property_get_overrides_only_approved_keys();
    uninstalled_wrapper_handles_a_missing_original_safely();
    read_callback_substitutes_recognized_value_and_preserves_metadata();
    read_callback_preserves_unrelated_values();
    read_callback_handles_missing_functions();
    return test_support::finish("property_hooks_test");
}

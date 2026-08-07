#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>

#include "s26spoof/core.hpp"
#include "s26spoof/identity.hpp"
#include "test_support.hpp"

namespace {

using s26spoof::copy_property_value;
using s26spoof::find_property_override;
using s26spoof::is_target_process;

void target_process_matching_catches_prefix_leaks() {
    EXPECT_TRUE(is_target_process("com.ruanmei.ithome"));
    EXPECT_TRUE(is_target_process("com.ruanmei.ithome:web"));
    EXPECT_TRUE(is_target_process("com.ruanmei.ithome:push:worker"));

    EXPECT_FALSE(is_target_process(nullptr));
    EXPECT_FALSE(is_target_process(""));
    EXPECT_FALSE(is_target_process("com.ruanmei.ithome:"));
    EXPECT_FALSE(is_target_process("com.ruanmei.ithome2"));
    EXPECT_FALSE(is_target_process("com.ruanmei.ithome.web"));
    EXPECT_FALSE(is_target_process("system_server"));
}

void all_approved_product_aliases_return_literal_identity() {
    constexpr const char *prefixes[] = {
        "ro.product.",
        "ro.product.system.",
        "ro.product.vendor.",
        "ro.product.product.",
        "ro.product.odm.",
        "ro.product.system_ext.",
    };
    struct ExpectedProperty {
        const char *suffix;
        const char *value;
    };
    constexpr ExpectedProperty properties[] = {
        {"manufacturer", "samsung"},
        {"brand", "samsung"},
        {"model", "SM-S9480"},
        {"device", "s26ultra"},
        {"name", "s26ultrachn"},
    };

    char key[96] = {};
    for (const char *prefix : prefixes) {
        for (const ExpectedProperty &property : properties) {
            const int length = std::snprintf(key, sizeof(key), "%s%s", prefix,
                                             property.suffix);
            EXPECT_TRUE(length > 0);
            EXPECT_TRUE(static_cast<std::size_t>(length) < sizeof(key));
            EXPECT_STREQ(find_property_override(key), property.value);
        }
    }
}

void unrelated_properties_never_receive_an_override() {
    EXPECT_NULL(find_property_override(nullptr));
    EXPECT_NULL(find_property_override(""));
    EXPECT_NULL(find_property_override("ro.product.model.extra"));
    EXPECT_NULL(find_property_override("ro.product.vendor"));
    EXPECT_NULL(find_property_override("ro.product.vendor."));
    EXPECT_NULL(find_property_override("ro.build.version.release"));
    EXPECT_NULL(find_property_override("ro.build.version.sdk"));
    EXPECT_NULL(find_property_override("ro.build.fingerprint"));
    EXPECT_NULL(find_property_override("ro.serialno"));
    EXPECT_NULL(find_property_override("ro.hardware"));
}

void bounded_copy_catches_overflow_and_termination_bugs() {
    char output[92] = {};
    EXPECT_EQ(copy_property_value("SM-S9480", output, sizeof(output)), 8);
    EXPECT_STREQ(output, "SM-S9480");

    std::memset(output, 'x', sizeof(output));
    EXPECT_EQ(copy_property_value("abcd", output, 3), 2);
    EXPECT_STREQ(output, "ab");

    output[0] = 'x';
    EXPECT_EQ(copy_property_value("", output, sizeof(output)), 0);
    EXPECT_STREQ(output, "");

    EXPECT_EQ(copy_property_value(nullptr, output, sizeof(output)), -1);
    EXPECT_EQ(copy_property_value("value", nullptr, sizeof(output)), -1);
    EXPECT_EQ(copy_property_value("value", output, 0), -1);
}

void build_field_table_is_complete_and_scoped() {
    EXPECT_STREQ(s26spoof::kManufacturer, "samsung");
    EXPECT_STREQ(s26spoof::kBrand, "samsung");
    EXPECT_STREQ(s26spoof::kModel, "SM-S9480");
    EXPECT_STREQ(s26spoof::kDevice, "s26ultra");
    EXPECT_STREQ(s26spoof::kProduct, "s26ultrachn");
    EXPECT_EQ(std::size(s26spoof::kBuildFields), static_cast<std::size_t>(5));
    EXPECT_STREQ(s26spoof::kBuildFields[0].name, "MANUFACTURER");
    EXPECT_STREQ(s26spoof::kBuildFields[0].value, "samsung");
    EXPECT_STREQ(s26spoof::kBuildFields[1].name, "BRAND");
    EXPECT_STREQ(s26spoof::kBuildFields[2].name, "MODEL");
    EXPECT_STREQ(s26spoof::kBuildFields[2].value, "SM-S9480");
    EXPECT_STREQ(s26spoof::kBuildFields[3].name, "DEVICE");
    EXPECT_STREQ(s26spoof::kBuildFields[3].value, "s26ultra");
    EXPECT_STREQ(s26spoof::kBuildFields[4].name, "PRODUCT");
    EXPECT_STREQ(s26spoof::kBuildFields[4].value, "s26ultrachn");
}

}  // namespace

int main() {
    target_process_matching_catches_prefix_leaks();
    all_approved_product_aliases_return_literal_identity();
    unrelated_properties_never_receive_an_override();
    bounded_copy_catches_overflow_and_termination_bugs();
    build_field_table_is_complete_and_scoped();
    return test_support::finish("core_test");
}

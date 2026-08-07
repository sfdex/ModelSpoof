#pragma once

namespace s26spoof {

struct BuildField {
    const char *name;
    const char *value;
};

inline constexpr char kPackageName[] = "com.ruanmei.ithome";

inline constexpr BuildField kBuildFields[] = {
    {"MANUFACTURER", "samsung"},
    {"BRAND", "samsung"},
    {"MODEL", "SM-S9480"},
    {"DEVICE", "s26ultra"},
    {"PRODUCT", "s26ultrachn"},
};

}  // namespace s26spoof

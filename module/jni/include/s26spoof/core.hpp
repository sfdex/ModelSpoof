#pragma once

#include <cstddef>

namespace s26spoof {

bool is_target_process(const char *name) noexcept;

const char *find_property_override(const char *key) noexcept;

int copy_property_value(const char *value, char *destination,
                        std::size_t capacity) noexcept;

}  // namespace s26spoof

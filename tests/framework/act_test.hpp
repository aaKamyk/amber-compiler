#pragma once

#include <functional>
#include <iostream>
#include <source_location>
#include <string>
#include <vector>

#include "fmt/ostream.h"

namespace act_test {

inline constexpr std::int32_t SUCCESS_CODE = 0;
inline constexpr std::int32_t ERROR_CODE = 1;

struct TestCase {
    std::string name;
    std::function<void()> function;
};

std::vector<TestCase>& cases();
std::int32_t& current_failures();
std::int32_t run_all();
void register_test(std::string name, std::function<void()> function);

template <typename TActual, typename TExpected>
bool expect_eq(
    const TActual& actual, const TExpected& expected, const std::string_view message = "",
    const std::source_location location = std::source_location::current()
) {
    if (actual != expected) {
        current_failures()++;
        fmt::println(std::cerr, "[FAIL]: {}", message);
        fmt::println(
            std::cerr, "{}:{} (actual: {}, expected: {})", location.file_name(),
            location.line(), actual, expected
        );
        current_failures()++;
        return false;
    }
    return true;
}

inline bool expect_true(
    const bool condition, const std::string_view message = "",
    const std::source_location location = std::source_location::current()
) {
    if (!condition) {
        current_failures()++;
        fmt::println(std::cerr, "[FAIL]: {}", message);
        fmt::println(std::cerr, "{}:{} ", location.file_name(), location.line());
        current_failures()++;
        return false;
    }
    return true;
}

}  // namespace act_test
#pragma once

#include <charconv>
#include <cstdint>

#include "option.hpp"

namespace lib {

template <typename T>
    requires(std::integral<T>)
[[nodiscard]] option::Option<T> parse(
    const std::string_view chars, const std::int32_t base = 10
) {
    T value{};
    const auto* begin = chars.data();
    const auto* end = chars.data() + chars.size();

    const auto [ptr, ec] = std::from_chars(begin, end, value, base);

    if (ec != std::errc{} || ptr != end) { return option::None; }
    return option::some(std::move(value));
}

template <typename T>
    requires(std::floating_point<T>)
[[nodiscard]] option::Option<T> parse(const std::string_view chars) {
    T value{};
    const auto* begin = chars.data();
    const auto* end = chars.data() + chars.size();

    const auto [ptr, ec] = std::from_chars(begin, end, value);

    if (ec != std::errc{} || ptr != end) { return option::None; }
    return option::some(std::move(value));
}

}  // namespace lib
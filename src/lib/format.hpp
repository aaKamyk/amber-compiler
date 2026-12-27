#pragma once

#include "fmt/format.h"
#include "lib/option.hpp"

template <typename T>
    requires fmt::is_formattable<std::remove_cvref_t<T>>::value
struct fmt::formatter<lib::option::Option<T>> {
    [[nodiscard]] static constexpr auto parse(const fmt::format_parse_context& ctx) {
        return ctx.begin();
    }

    [[nodiscard]] static auto format(
        const lib::option::Option<T>& opt, fmt::format_context& ctx
    ) {
        if (!opt.has_some()) { return fmt::format_to(ctx.out(), "None"); }
        return fmt::format_to(ctx.out(), "Some({})", opt.get());
    }
};

template <typename T>
    requires std::same_as<T, void> || std::same_as<T, lib::option::UnitType>
struct fmt::formatter<lib::option::Option<T>> {
    [[nodiscard]] static constexpr auto parse(const fmt::format_parse_context& ctx) {
        return ctx.begin();
    }

    [[nodiscard]] static auto format(
        const lib::option::Option<T>& opt, fmt::format_context& ctx
    ) {
        return fmt::format_to(ctx.out(), "{}", opt.has_some() ? "Some(())" : "None");
    }
};

template <>
struct fmt::formatter<lib::option::NoneType> {
    [[nodiscard]] static constexpr auto parse(const fmt::format_parse_context& ctx) {
        return ctx.begin();
    }

    [[nodiscard]] static auto format(lib::option::NoneType, fmt::format_context& ctx) {
        return fmt::format_to(ctx.out(), "None");
    }
};
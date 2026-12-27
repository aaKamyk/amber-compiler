#pragma once

#include <meta>
#include <type_traits>
#include <variant>

namespace meta {

template <typename T, typename Variant>
struct is_variant_member : std::false_type {};

template <typename T, typename... Types>
struct is_variant_member<T, std::variant<Types...>>
    : std::disjunction<std::is_same<std::decay_t<T>, Types>...> {};

template <typename T, typename Variant>
inline constexpr bool is_variant_member_v = is_variant_member<T, Variant>::value;

template <typename T, typename Variant>
concept variant_member = is_variant_member_v<T, Variant>;

template <typename TEnum>
    requires std::is_enum_v<TEnum>
constexpr std::string_view to_string(TEnum value) {
    template for (constexpr auto enumeration :
                  std::define_static_array(std::meta::enumerators_of(^^TEnum))) {
        if (value == [:enumeration:]) { return std::meta::identifier_of(enumeration); }
    }
    return "<unknown>";
}

}  // namespace meta
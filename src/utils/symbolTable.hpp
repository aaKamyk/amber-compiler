#pragma once

#include <string>
#include <unordered_map>

#include "lib/option.hpp"
#include "type.hpp"

struct StringViewHash {
    using is_transparent = void;

    [[nodiscard]] std::size_t operator()(const std::string_view sv) const noexcept {
        return std::hash<std::string_view>{}(sv);
    }
};

struct SymbolMetadata {
    type::TypeID type{type::unit()};
    bool is_mut{false};

    constexpr bool operator==(const SymbolMetadata& other) const noexcept = default;
};

class SymbolTable {
public:
    static std::string get_unique_name(std::string_view name);

    bool has_symbol(std::string_view symbol) const;
    void add_symbol(std::string_view name, SymbolMetadata data);
    lib::option::Option<SymbolMetadata> get_metadata(std::string_view name) const;

private:
    std::unordered_map<std::string, SymbolMetadata, StringViewHash, std::equal_to<>>
        name_to_info;
};

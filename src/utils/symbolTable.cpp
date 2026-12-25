#include "symbolTable.hpp"

#include <algorithm>
#include <map>
#include <ranges>

#include "fmt/format.h"

using lib::option::Option;

std::string SymbolTable::get_unique_name(const std::string_view name) {
    static std::map<std::string, size_t, std::less<>> usages;

    auto it = usages.find(name);
    if (it == usages.end()) { it = usages.emplace(std::string{name}, 0).first; }
    return fmt::format("{}.{}", name, it->second);
}

bool SymbolTable::has_symbol(const std::string_view symbol) const {
    return name_to_info.contains(symbol);
}

void SymbolTable::add_symbol(const std::string_view name, SymbolMetadata data) {
    this->name_to_info.emplace(name, data);
}

Option<SymbolMetadata> SymbolTable::get_metadata(const std::string_view name) const {
    using namespace lib::option;

    if (const auto it = name_to_info.find(name); it != name_to_info.end()) {
        return some(it->second);
    }
    return None;
}
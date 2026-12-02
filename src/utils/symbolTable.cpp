#include "symbolTable.hpp"

#include <algorithm>
#include <map>
#include <ranges>

using lib::option::Option;

std::string SymbolTable::get_unique_name(const std::string_view name) {
    static std::map<std::string, size_t> usages;
    return std::string(name) + '.' + std::to_string(usages[name.data()]++);
}

bool SymbolTable::has_symbol(const std::string_view symbol) const {
    return name_to_info.contains(symbol.data());
}

void SymbolTable::add_symbol(const std::string_view name, SymbolMetadata data) {
    this->name_to_info.insert({name.data(), data});
}

Option<SymbolMetadata> SymbolTable::get_metadata(const std::string_view name) const {
    using namespace lib::option;

    if (const auto it = name_to_info.find(name.data()); it != name_to_info.end()) {
        return some(it->second);
    }
    return None;
}
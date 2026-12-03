#include "type.hpp"

#include <algorithm>
#include <map>
#include <ranges>

#include "fmt/format.h"
#include "lib/assert.hpp"

using lib::option::Option;
using lib::result::Result;

std::string type::TypeID::get_name() const {
    const auto& type = TypeRegistry::instance().get_type(*this);
    if (const auto* t = std::get_if<BuiltinType>(&type)) { return to_string(*t); }
    if (const auto* f = std::get_if<Function>(&type)) { return f->identifier.str(); }
    if (const auto* s = std::get_if<Struct>(&type)) { return s->identifier.str(); }
    if (const auto* a = std::get_if<Alias>(&type)) { return a->identifier.str(); }
    if (const auto* p = std::get_if<Pointer>(&type)) { return p->identifier.str(); }

    lib::assert(false, "Expected type to be a valid variant state");
    return {};
}

type::TypeID type::i8() noexcept {
    static TypeID i8_id = TypeRegistry::instance()
                              .get_type_id(Type{BuiltinType::I8})
                              .expect("Expect 'i8' to be registered");
    return i8_id;
}

type::TypeID type::i16() noexcept {
    static TypeID i16_id = TypeRegistry::instance()
                               .get_type_id(Type{BuiltinType::I16})
                               .expect("Expect 'i16' to be registered");
    return i16_id;
}

type::TypeID type::i32() noexcept {
    static TypeID i32_id = TypeRegistry::instance()
                               .get_type_id(Type{BuiltinType::I32})
                               .expect("Expect 'i32' to be registered");
    return i32_id;
}

type::TypeID type::i64() noexcept {
    static TypeID i64_id = TypeRegistry::instance()
                               .get_type_id(Type{BuiltinType::I64})
                               .expect("Expect 'i64' to be registered");
    return i64_id;
}

type::TypeID type::boolean() noexcept {
    static TypeID bool_id = TypeRegistry::instance()
                                .get_type_id(Type{BuiltinType::BOOLEAN})
                                .expect("Expect 'bool' to be registered");
    return bool_id;
}

type::TypeID type::unit() noexcept {
    static TypeID void_id = TypeRegistry::instance()
                                .get_type_id(Type{BuiltinType::UNIT})
                                .expect("Expect 'unit' to be registered");
    return void_id;
}

type::TypeID type::inferred() noexcept {
    static TypeID auto_id = TypeRegistry::instance()
                                .get_type_id(Type{BuiltinType::INFERRED})
                                .expect("Expect 'auto' to be registered");
    return auto_id;
}

std::string type::Function::to_string() const {
    return this->identifier.name;
}

std::string type::StructField::to_string() const {
    return this->identifier.name;
}

std::string type::Struct::to_string() const {
    return this->identifier.name;
}

std::string type::Alias::to_string() const {
    return this->identifier.name;
}

std::string type::Pointer::to_string() const {
    return this->identifier.name;
}

bool type::Type::same_as(const type::Type& other) const {
    return std::visit([this](auto&& t) { return this->same_as(t); }, other);
}

std::string type::Type::to_string() const {
    return std::visit(
        [](auto&& type) -> std::string { return type::to_string(type); }, *this
    );
}

bool type::Type::same_as(const BuiltinType t) const {
    if (const auto* builtin = std::get_if<BuiltinType>(this)) { return *builtin == t; }
    return false;
}

bool type::Type::same_as(const Function& f) const {
    if (const auto* func = std::get_if<Function>(this)) {
        return func->identifier == f.identifier;
    }
    return false;
}

bool type::Type::same_as(const Struct& s) const {
    if (const auto* struc = std::get_if<Struct>(this)) {
        return struc->identifier == s.identifier;
    }
    return false;
}

bool type::Type::same_as(const Alias& a) const {
    if (const auto* alias = std::get_if<Alias>(this)) {
        return TypeRegistry::instance().get_type(alias->underlying).same_as(a);
    }
    return this->same_as(TypeRegistry::instance().get_type(a.underlying));
}

bool type::Type::same_as(const Pointer& p) const {
    if (const auto* ptr = std::get_if<Pointer>(this)) {
        return ptr->underlying == p.underlying;
    }
    return false;
}

type::TypeRegistry& type::TypeRegistry::instance() {
    static TypeRegistry instance;
    return instance;
}

Result<type::TypeID, type::TypeRegisterError> type::TypeRegistry::register_type(
    Type type
) {
    using Result = Result<type::TypeID, type::TypeRegisterError>;

    if (std::ranges::find(this->types, type) != types.end()) {
        return Result::Err(TypeRegisterError::ALREADY_REGISTERED);
    }

    const auto& t = types.emplace_back(std::move(type));
    return Result::Ok(
        TypeRegistry::get_type_id(t).expect(
            "Expect type to be registered by previous line"
        )
    );
}

const type::Type& type::TypeRegistry::get_type(const TypeID id) const {
    lib::assert(id.id >= this->types.size(), "Expected TypeID to be within bounds");
    return this->types[id.id];
}

type::Type& type::TypeRegistry::get_type(const TypeID id) {
    lib::assert(id.id >= this->types.size(), "Expected TypeID to be within bounds");
    return this->types[id.id];
}

Option<type::TypeID> type::TypeRegistry::get_type_id(const Type& type) const {
    using namespace lib::option;

    const auto it = std::ranges::find(this->types, type);
    if (it == this->types.end()) { return None; }

    return some(TypeID(std::distance(this->types.begin(), it)));
}

Option<type::TypeID> type::TypeRegistry::get_type_id(std::string_view name) const {
    using namespace lib::option;

    const auto it = std::ranges::find_if(this->types, [&name](const Type& t) -> bool {
        return t.to_string() == name;
    });
    if (it == this->types.end()) { return None; }
    return some(TypeID(std::distance(this->types.begin(), it)));
}

Option<type::TypeID> type::TypeRegistry::get_type_id(const ast::Type& type) const {
    if (const auto* builtin_type = std::get_if<BuiltinType>(&type);
        builtin_type != nullptr) {
        return this->get_type_id(Type{*builtin_type});
    }

    const auto& ident = std::get<AtomIdentifier>(type);
    return this->get_type_id(ident.name);
}

std::vector<type::TypeID> type::TypeRegistry::type_ids() const {
    auto id_view = std::views::iota(this->types.begin(), this->types.end()) |
                   std::views::transform([this](auto&& iter) -> TypeID {
                       return TypeID(std::distance(this->types.begin(), iter));
                   });

    return {id_view.begin(), id_view.end()};
}

type::TypeRegistry::TypeRegistry() {
    /// Register builtin types
    this->register_type(Type{BuiltinType::I8})
        .expect("Expect to only register 'i8' once");
    this->register_type(Type{BuiltinType::I16})
        .expect("Expect to only register 'i16' once");
    this->register_type(Type{BuiltinType::I32})
        .expect("Expect to only register 'i32' once");
    this->register_type(Type{BuiltinType::I64})
        .expect("Expect to only register 'i64' once");

    this->register_type(Type{BuiltinType::BOOLEAN})
        .expect("Expect to only register 'bool' once");

    this->register_type(Type{BuiltinType::UNIT})
        .expect("Expect to only register 'unit' once");
    this->register_type(Type{BuiltinType::INFERRED})
        .expect("Expect to only register 'auto' once");
}

std::string type::to_string(const Type& type) {
    return type.to_string();
}

std::string type::to_string(const BuiltinType type) {
    // clang-format off
    static const std::map<type::BuiltinType, const char*> type_strings = {
        {type::BuiltinType::I64, "i64"},
        {type::BuiltinType::I32, "i32"},
        {type::BuiltinType::I16, "i16"},
        {type::BuiltinType::I8, "i8"},
        {type::BuiltinType::BOOLEAN, "bool"},
        {type::BuiltinType::UNIT, "unit"},
        {type::BuiltinType::INFERRED, "auto"},
    };
    // clang-format on

    lib::assert(
        type_strings.contains(type), "Expected type to be a valid BuiltinType variant"
    );
    return type_strings.at(type);
}

std::string type::to_string(const TypeID id) {
    return std::string{id.get_name()};
}

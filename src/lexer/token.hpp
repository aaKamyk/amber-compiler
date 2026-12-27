#pragma once

#include <cstdint>
#include <string>
#include <variant>

#include "fmt/base.h"
#include "lib/meta.hpp"
#include "source-prep/source_file.hpp"

// clang-format off
enum class TokenType : uint8_t {
    // --- special ---
    TOKEN_EOF,
    NONE,
    // --- Keywords ---
    IF,         // statements
    ELSE,
    WHILE,
    FN,         // declarations
    LET,
    STRUCT,
    RETURN,
    TRUE,       // built-in values
    FALSE,
    // --- Types ---
    I64,
    I32,
    I16,
    I8,
    BOOL,
    VOID,
    // --- identifiers & literals ---
    IDENTIFIER,
    INTEGER_LITERAL,
    // --- braces & punctuation ---
    CURLY_BRACE_START,
    CURLY_BRACE_END,
    PAREN_START,
    PAREN_END,
    SEMICOLON,
    COLON,
    DOT,
    COMMA,
    ARROW,  // ->
    // --- operators ---
    PLUS,
    MINUS,
    ASTERISK,
    DIVIDE,
    EQUALS,
    EQUALS_EQUALS,
    NOT_EQUALS,
    GREATER_THAN,
    LESS_THAN,
    GREATER_EQUAL_THAN,
    LESS_EQUAL_THAN,
    // --- bitwise operators ---
    BIT_AND,
    BIT_OR,
    BIT_XOR,
    BIT_NOT,
    // --- logical operators ---
    LOGICAL_AND,
    LOGICAL_OR,
    LOGICAL_NOT,
    // --- cast operator ---
    AS,
    // --- comments & ignorable ---
    WHITESPACE,
    COMMENT,
    BLOCK_COMMENT,
};
// clang-format on

using TokenData = std::variant<std::monostate, std::string>;

struct Token {
    TokenData data{std::monostate{}};
    TokenType type{};
    SourceSpan span{};

    [[nodiscard]] constexpr bool operator==(const Token&) const = default;

    [[nodiscard]] std::string to_string() const;
    [[nodiscard]] constexpr bool is_ignorable() const;
    [[nodiscard]] constexpr bool is_whitespace() const;
    [[nodiscard]] constexpr bool is_comment() const;
};

constexpr bool Token::is_ignorable() const {
    return this->is_whitespace() || this->is_comment();
}

constexpr bool Token::is_whitespace() const {
    return this->type == TokenType::WHITESPACE;
}

constexpr bool Token::is_comment() const {
    return this->type == TokenType::COMMENT || this->type == TokenType::BLOCK_COMMENT;
}

template <>
struct fmt::formatter<TokenType> {
    [[nodiscard]] static constexpr auto parse(const fmt::format_parse_context& ctx) {
        return ctx.begin();
    }

    [[nodiscard]] static auto format(
        const TokenType token_type, fmt::format_context& ctx
    ) {
        return fmt::format_to(ctx.out(), "{}", meta::to_string(token_type));
    }
};

template <>
struct fmt::formatter<Token> {
    [[nodiscard]] static constexpr auto parse(const fmt::format_parse_context& ctx) {
        return ctx.begin();
    }

    static auto format(const Token& token, fmt::format_context& ctx) {
        return fmt::format_to(ctx.out(), "{}", token.to_string());
    }
};

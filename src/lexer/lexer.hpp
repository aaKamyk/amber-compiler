#pragma once

#include <vector>

#include "lex_options.hpp"
#include "token.hpp"
#include "utils/context.hpp"

namespace lxr {
class Lexer {
public:
    explicit Lexer(
        const SourceFile& input, CompilationContext& context,
        const LexOptions options = {}
    )
        : m_source_file(input), m_ctx(context), m_options(options) {
        this->m_remaining = {.start = 0, .size = m_source_file.size()};
    }

    std::vector<Token> lex();

private:
    [[nodiscard]] Token next_token();
    [[nodiscard]] Token consume_token(
        TokenType type, TokenData data = std::monostate{}, std::size_t len = 1
    );

    [[nodiscard]] Token comment_token();
    [[nodiscard]] Token block_comment_token();

    [[nodiscard]] int peek(size_t offset = 0) const;
    [[nodiscard]] int previous() const;
    [[nodiscard]] int current() const { return this->peek(0); }
    [[nodiscard]] int next() const { return this->peek(1); }
    void consume(size_t n = 1);
    void append_or_ignore(Token token);

    [[nodiscard]] std::size_t get_digit_len() const;
    [[nodiscard]] std::size_t get_whitespace_len() const;
    [[nodiscard]] std::size_t get_identifier_len() const;
    [[nodiscard]] std::size_t get_comment_length() const;
    [[nodiscard]] std::size_t get_block_comment_length() const;

    [[nodiscard]] lib::option::Option<SourceSpan> get_view(std::size_t len) const;
    [[nodiscard]] static TokenType get_keyword(std::string_view name);
    [[nodiscard]] static constexpr bool is_identifier_start(int chr);
    [[nodiscard]] static constexpr bool is_identifier_char(int chr);
    [[nodiscard]] static constexpr bool is_whitespace_char(int chr);
    [[nodiscard]] static constexpr bool is_vertical_whitespace_char(int chr);
    [[nodiscard]] static constexpr bool is_digit(int chr);

    std::vector<Token> m_tokens;
    const SourceFile& m_source_file;
    SourceSpan m_remaining{};
    CompilationContext& m_ctx;
    LexOptions m_options{};
};

constexpr bool Lexer::is_identifier_start(const int chr) {
    return std::isalpha(chr) != 0;
}

constexpr bool Lexer::is_identifier_char(const int chr) {
    return std::isalnum(chr) != 0 || chr == '_';
}

constexpr bool Lexer::is_whitespace_char(const int chr) {
    return chr == ' ' || chr == '\t';
}

constexpr bool Lexer::is_vertical_whitespace_char(const int chr) {
    return chr == '\n' || chr == '\r';
}

constexpr bool Lexer::is_digit(const int chr) {
    return std::isdigit(chr) != 0;
}

std::vector<Token> lex(
    const SourceFile& input, CompilationContext& ctx, lxr::LexOptions options = {}
);
}  // namespace lxr
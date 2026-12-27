#include "lexer.hpp"

#include <iostream>
#include <map>

#include "utils/context.hpp"

using lib::option::Option;

std::vector<Token> lxr::Lexer::lex() {
    while (true) {
        auto token = this->next_token();
        const bool is_end = token.type == TokenType::TOKEN_EOF;
        this->append_or_ignore(std::move(token));
        if (is_end) { return std::move(m_tokens); }
    }
}

Token lxr::Lexer::next_token() {
    switch (const int first_char = this->peek()) {
        // --- whitespace & eof ---
        case EOF:
            return this->consume_token(TokenType::TOKEN_EOF, std::monostate{}, 0);
        case '\r':
        case '\n':
            return this->consume_token(TokenType::WHITESPACE);
        // --- simple braces & punctuation ---
        case '{':
            return this->consume_token(TokenType::CURLY_BRACE_START);
        case '}':
            return this->consume_token(TokenType::CURLY_BRACE_END);
        case '(':
            return this->consume_token(TokenType::PAREN_START);
        case ')':
            return this->consume_token(TokenType::PAREN_END);
        case ';':
            return this->consume_token(TokenType::SEMICOLON);
        case ':':
            return this->consume_token(TokenType::COLON);
        case '.':
            return this->consume_token(TokenType::DOT);
        case ',':
            return this->consume_token(TokenType::COMMA);
        // --- operators ---
        case '+':
            return this->consume_token(TokenType::PLUS);
        case '-': {
            if (peek(1) == '>') {
                return this->consume_token(TokenType::ARROW, std::monostate{}, 2);
            }
            return this->consume_token(TokenType::MINUS);
        }
        case '*':
            return this->consume_token(TokenType::ASTERISK);
        case '/': {
            switch (this->peek(1)) {
                case '/':
                    return this->comment_token();
                case '*':
                    return this->block_comment_token();
                default:
                    return this->consume_token(TokenType::DIVIDE);
            }
        }
        // --- logical operators ---
        case '>': {
            if (peek(1) == '=') {
                return this->consume_token(
                    TokenType::GREATER_EQUAL_THAN, std::monostate{}, 2
                );
            }
            return this->consume_token(TokenType::GREATER_THAN);
        }
        case '<': {
            if (peek(1) == '=') {
                return this->consume_token(
                    TokenType::LESS_EQUAL_THAN, std::monostate{}, 2
                );
            }
            return this->consume_token(TokenType::LESS_THAN);
        }
        case '=': {
            if (peek(1) == '=') {
                return this->consume_token(TokenType::EQUALS_EQUALS, std::monostate{}, 2);
            }
            return this->consume_token(TokenType::EQUALS);
        }
        case '!': {
            if (peek(1) == '=') {
                return this->consume_token(TokenType::NOT_EQUALS, std::monostate{}, 2);
            }
            return this->consume_token(TokenType::LOGICAL_NOT);
        }
        // --- bitwise operators ---
        case '&': {
            if (peek(1) == '&') {
                return this->consume_token(TokenType::LOGICAL_AND, std::monostate{}, 2);
            }
            return this->consume_token(TokenType::BIT_AND);
        }
        case '|': {
            if (peek(1) == '|') {
                return this->consume_token(TokenType::LOGICAL_OR, std::monostate{}, 2);
            }
            return this->consume_token(TokenType::BIT_OR);
        }
        case '^':
            return this->consume_token(TokenType::BIT_XOR);
        case '~':
            return this->consume_token(TokenType::BIT_NOT);
        default: {
            if (is_digit(first_char)) {
                const auto digit_len = get_digit_len();
                const auto digit_span = this->get_view(digit_len).expect(
                    "Expected digit_len to be less than size of file"
                );
                auto digit_string = this->m_source_file.get_string(digit_span).unwrap();
                return this->consume_token(
                    TokenType::INTEGER_LITERAL, std::move(digit_string), digit_len
                );
            }
            if (is_identifier_start(first_char)) {
                const auto ident_len = this->get_identifier_len();
                const auto ident_span = this->get_view(ident_len).expect(
                    "Expected ident_len to be less than size of file"
                );
                const auto type = Lexer::get_keyword(
                    this->m_source_file.get_string_view(ident_span).unwrap()
                );
                if (type == TokenType::IDENTIFIER) {
                    return this->consume_token(
                        TokenType::IDENTIFIER,
                        this->m_source_file.get_string(ident_span).unwrap(), ident_len
                    );
                }
                return this->consume_token(type, std::monostate{}, ident_len);
            }
            if (is_whitespace_char(first_char)) {
                const auto whitespace_len = this->get_whitespace_len();
                return this->consume_token(
                    TokenType::WHITESPACE, std::monostate{}, whitespace_len
                );
            }

            std::cerr << "Encountered unknown lexeme\n";
            return this->consume_token(TokenType::NONE);
        }
    }
}

Token lxr::Lexer::consume_token(
    const TokenType type, TokenData data, const std::size_t len
) {
    const auto token_span = this->m_remaining.subspan(0, len);
    this->consume(len);
    return Token{.data = std::move(data), .type = type, .span = token_span};
}

Token lxr::Lexer::comment_token() {
    lib::assert(this->current() == '/' && this->next() == '/');

    this->consume(2);
    const auto comment_len = this->get_comment_length();
    const auto comment_span =
        this->get_view(comment_len)
            .expect("Lexer::get_comment_length always returns a valid length");
    auto comment_data =
        this->m_options.m_keep_comments
            ? TokenData{this->m_source_file.get_string(comment_span)
                            .expect("Lexer::get_view returns a safe span")}
            : std::monostate{};
    return this->consume_token(TokenType::COMMENT, std::move(comment_data), comment_len);
}

Token lxr::Lexer::block_comment_token() {
    lib::assert(this->peek(0) == '/' && this->peek(1) == '*');

    this->consume(2);
    const auto block_comment_len = this->get_block_comment_length();
    const auto block_comment_span =
        this->get_view(block_comment_len - 2)
            .expect(
                "Lexer::get_block_comment_length always returns a valid length that "
                "includes the trailing `*/`"
            );
    auto block_comment_data =
        this->m_options.m_keep_comments
            ? TokenData{this->m_source_file.get_string(block_comment_span)
                            .expect("Lexer::get_view returns a safe span")}
            : std::monostate{};
    const auto token = this->consume_token(
        TokenType::BLOCK_COMMENT, std::move(block_comment_data), block_comment_len - 2
    );
    this->consume(2);
    return token;
}

int lxr::Lexer::peek(const size_t offset) const {
    const std::size_t current = this->m_remaining.start;
    const std::size_t target = current + offset;

    if (target >= this->m_source_file.size()) { return EOF; }
    return static_cast<int>(this->m_source_file.bytes()[target]);
}

int lxr::Lexer::previous() const {
    const std::size_t current = this->m_remaining.start;
    if (current < 1) { return EOF; }

    return static_cast<int>(this->m_source_file.bytes()[current - 1]);
}

void lxr::Lexer::consume(const size_t n) {
    this->m_remaining = this->m_remaining.subspan(n, SourceSpan::until_end);
}

void lxr::Lexer::append_or_ignore(Token token) {
    if (this->m_options.m_keep_comments == false && token.is_comment()) { return; }
    if (this->m_options.m_keep_whitespace == false && token.is_whitespace()) { return; }
    this->m_tokens.emplace_back(std::move(token));
}

size_t lxr::Lexer::get_digit_len() const {
    size_t digit_len = 0;
    while (is_digit(this->peek(digit_len))) { digit_len++; }
    return digit_len;
}

size_t lxr::Lexer::get_whitespace_len() const {
    size_t whitespace_len = 0;
    while (is_whitespace_char(this->peek(whitespace_len))) { whitespace_len++; }
    return whitespace_len;
}

size_t lxr::Lexer::get_identifier_len() const {
    size_t identifier_len = 0;
    if (!is_identifier_start(this->peek(identifier_len))) { return identifier_len; }
    while (is_identifier_char(this->peek(identifier_len))) { identifier_len++; }
    return identifier_len;
}

size_t lxr::Lexer::get_comment_length() const {
    std::size_t length = 0;
    while (this->peek(length) != '\r' && this->peek(length) != '\n' &&
           this->peek(length) != EOF) {
        length++;
    }
    return length;
}

std::size_t lxr::Lexer::get_block_comment_length() const {
    std::size_t length = 0;
    while (true) {
        const int ch = this->peek(length);
        if (ch == EOF) { return length; }
        if (ch == '*' && this->peek(length + 1) == '/') { return length + 2; }
        length++;
    }
    return length;
}

Option<SourceSpan> lxr::Lexer::get_view(const std::size_t len) const {
    using namespace lib::option;

    if (const std::size_t remaining = this->m_remaining.size; len > remaining) {
        return none<SourceSpan>();
    }

    return some(this->m_remaining.subspan(0, len));
}

TokenType lxr::Lexer::get_keyword(const std::string_view name) {
    static const std::map<std::string_view, TokenType> keywords = {
        /// statement keywords
        {"if", TokenType::IF},
        {"else", TokenType::ELSE},
        {"while", TokenType::WHILE},
        {"return", TokenType::RETURN},
        /// declarations
        {"fn", TokenType::FN},
        {"let", TokenType::LET},
        {"struct", TokenType::STRUCT},
        /// built-in values
        {"true", TokenType::TRUE},
        {"false", TokenType::FALSE},
        /// built-in types
        {"i64", TokenType::I64},
        {"i32", TokenType::I32},
        {"i16", TokenType::I16},
        {"i8", TokenType::I8},
        {"bool", TokenType::BOOL},
        {"void", TokenType::VOID},
        /// cast operator
        {"as", TokenType::AS},
    };
    if (!keywords.contains(name)) { return TokenType::IDENTIFIER; }
    return keywords.at(name);
}

std::vector<Token> lxr::lex(
    const SourceFile& input, CompilationContext& ctx, const LexOptions options
) {
    Lexer lexer{input, ctx, options};
    return lexer.lex();
}
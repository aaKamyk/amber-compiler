#include "test_lexer.hpp"

#include <ranges>

#include "act_test.hpp"
#include "lexer/lexer.hpp"
#include "lexer/token.hpp"
#include "utils/context.hpp"

static std::vector<Token> lex_string(
    const std::string_view source, const lxr::LexOptions options = {}
) {
    const auto file = SourceFile::from_string(source).unwrap();
    CompilationContext ctx;
    return lxr::lex(file, ctx, options);
}

static void test_lex_empty_string() {
    const auto tokens = lex_string(" ");

    act_test::expect_eq(
        *tokens.begin(), Token{
                             .data = std::monostate{},
                             .type = TokenType::TOKEN_EOF,
                             .span = SourceSpan{.start = 1, .size = 0}
                         }
    );
}

static void test_lex_keyword() {
    constexpr std::string_view input =
        R"(if iffy else lse while whi fn let lets struct return returns true false i8 i16 i32 i64 bool void)";
    constexpr std::array output = {
        TokenType::IF,         TokenType::IDENTIFIER, TokenType::ELSE,
        TokenType::IDENTIFIER, TokenType::WHILE,      TokenType::IDENTIFIER,
        TokenType::FN,         TokenType::LET,        TokenType::IDENTIFIER,
        TokenType::STRUCT,     TokenType::RETURN,     TokenType::IDENTIFIER,
        TokenType::TRUE,       TokenType::FALSE,      TokenType::I8,
        TokenType::I16,        TokenType::I32,        TokenType::I64,
        TokenType::BOOL,       TokenType::VOID,       TokenType::TOKEN_EOF,
    };

    const auto tokens = lex_string(input);
    act_test::expect_eq(
        output.size(), tokens.size(), "Expect exactly output.size() tokens to be lexed"
    );

    for (const auto [lexed, expected] : std::ranges::views::zip(tokens, output)) {
        act_test::expect_eq(lexed.type, expected);
    }
}

static void test_lex_operator() {
    constexpr std::string_view input = R"(-> == != <= >= && || - = ! < > & |)";
    constexpr std::array output = {
        TokenType::ARROW,
        TokenType::EQUALS_EQUALS,
        TokenType::NOT_EQUALS,
        TokenType::LESS_EQUAL_THAN,
        TokenType::GREATER_EQUAL_THAN,
        TokenType::LOGICAL_AND,
        TokenType::LOGICAL_OR,
        TokenType::MINUS,
        TokenType::EQUALS,
        TokenType::LOGICAL_NOT,
        TokenType::LESS_THAN,
        TokenType::GREATER_THAN,
        TokenType::BIT_AND,
        TokenType::BIT_OR,
        TokenType::TOKEN_EOF,
    };

    const auto tokens = lex_string(input);
    act_test::expect_eq(
        output.size(), tokens.size(), "Expect exactly output.size() tokens to be lexed"
    );

    for (const auto [lexed, expected] : std::ranges::views::zip(tokens, output)) {
        act_test::expect_eq(lexed.type, expected);
    }
}

static void test_lex_comment() {
    constexpr std::string_view input = "// line comment\n/* block comment */";
    const std::array output = {
        Token{
            .data = std::string{" line comment"},
            .type = TokenType::COMMENT,
            .span = SourceSpan{.start = 2, .size = 13}
        },
        Token{
            .data = std::string{" block comment "},
            .type = TokenType::BLOCK_COMMENT,
            .span = SourceSpan{.start = 18, .size = 15}
        },
        Token{
            .data = std::monostate{},
            .type = TokenType::TOKEN_EOF,
            .span = SourceSpan{.start = 35, .size = 0}
        }
    };

    const auto tokens = lex_string(input, lxr::LexOptions::keep_comments());
    act_test::expect_eq(
        tokens.size(), output.size(), "Expect exactly output.size() tokens to be lexed"
    );
    for (const auto [lexed, expected] : std::ranges::views::zip(tokens, output)) {
        act_test::expect_eq(lexed, expected);
    }
}

void register_lexer_tests() {
    act_test::register_test("lex::lex_empty_string", test_lex_empty_string);
    act_test::register_test("lex::lex_keyword", test_lex_keyword);
    act_test::register_test("lex::operator", test_lex_operator);
    act_test::register_test("lex::comment", test_lex_comment);
}
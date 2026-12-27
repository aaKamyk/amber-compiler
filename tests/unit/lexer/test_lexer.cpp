#include "test_lexer.hpp"

#include <ranges>

#include "act_test.hpp"
#include "lexer/lexer.hpp"
#include "lexer/token.hpp"
#include "utils/context.hpp"

static std::vector<Token> lex_string(const std::string_view source) {
    const auto file = SourceFile::from_string(source).unwrap();
    CompilationContext ctx;
    return lxr::lex(file, ctx);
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
        R"(if iffy return returns true false i8 i16 i32 i64 bool void)";
    constexpr std::array output = {
        TokenType::IF,   TokenType::IDENTIFIER, TokenType::RETURN, TokenType::IDENTIFIER,
        TokenType::TRUE, TokenType::FALSE,      TokenType::I8,     TokenType::I16,
        TokenType::I32,  TokenType::I64,        TokenType::BOOL,   TokenType::VOID
    };

    for (const auto tokens = lex_string(input);
         const auto [lexed, expected] : std::ranges::views::zip(tokens, output)) {
        act_test::expect_eq(lexed.type, expected);
    }
}

void register_lexer_tests() {
    act_test::register_test("lex::lex_empty_string", test_lex_empty_string);
    act_test::register_test("lex::lex_keyword", test_lex_keyword);
}
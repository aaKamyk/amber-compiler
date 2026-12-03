#pragma once

#include <map>
#include <optional>
#include <vector>

#include "lexer/token.hpp"
#include "lib/parse.hpp"
#include "node.hpp"
#include "utils/context.hpp"

namespace ast {
class Parser;

template <typename Node>
struct NodeParser {
    static std::unique_ptr<Node> parse(Parser& ctx) { return nullptr; }
};

template <>
struct NodeParser<Expression> {
    static std::unique_ptr<Expression> parse(Parser& ctx, int min_precedence = 0);
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens, CompilationContext& context)
        : m_tokens(std::move(tokens)), m_ctx(context) {}

    Program<type::ast::Type> parse();
    [[nodiscard]] bool was_successful() const { return m_successfully_parsed; }
    [[nodiscard]] const std::vector<SyntaxError>& get_errors() const {
        return m_ctx.syntax_errors();
    };

private:
    template <typename T>
    friend struct NodeParser;

    void consume(size_t n = 1);
    bool expect(TokenType type);
    template <typename... Types>
        requires(std::is_same_v<Types, TokenType> && ...)
    bool expect(Types... types) {
        const size_t start = save();
        if (!(expect(types) && ...)) {
            restore(start);
            return false;
        }
        return true;
    }
    [[nodiscard]] bool match(TokenType type, size_t offset = 0) const;
    template <typename... Types>
        requires(std::is_same_v<Types, TokenType> && ...)
    [[nodiscard]] bool match(Types... types) const {
        size_t index{0};
        return (match(types, index++) && ...);
    }
    template <typename... Types>
        requires(std::is_same_v<Types, TokenType> && ...)
    [[nodiscard]] bool match_any(Types... types) const {
        return (match(types) || ...);
    }

    void restore(size_t index);
    [[nodiscard]] size_t save() const { return m_current_token; }
    [[nodiscard]] Token peek(size_t offset = 0) const;
    [[nodiscard]] Token current_token() const;

    void add_error(std::string message, bool add_context = true);

    std::vector<Token> m_tokens;
    size_t m_current_token{};
    bool m_successfully_parsed{true};
    CompilationContext& m_ctx;

    template <typename T>
    std::unique_ptr<T> try_parse() {
        const auto start = save();
        const auto current_token = this->current_token();
        if (auto parse_result = NodeParser<T>::parse(*this)) {
            if constexpr (std::is_base_of_v<Node<type::ast::Type>, T>) {
                /// TODO
                parse_result->line = 0;
                parse_result->column = 0;
            }
            while (!m_ctx.syntax_errors().empty() &&
                   m_ctx.syntax_errors().back().token_num < m_current_token) {
                m_ctx.syntax_errors().pop_back();
            }
            return parse_result;
        }
        restore(start);
        return nullptr;
    }

    template <typename T>
        requires std::same_as<T, BinaryOperator> || std::same_as<T, UnaryOperator> ||
                 std::same_as<T, type::ast::Type>
    std::optional<T> try_parse() {
        const auto start = save();
        if (auto parse_result = NodeParser<T>::parse(*this)) {
            if (!m_ctx.syntax_errors().empty() &&
                m_ctx.syntax_errors().back().token_num < m_current_token) {
                m_ctx.syntax_errors().pop_back();
            }
            return parse_result;
        }
        restore(start);
        return std::nullopt;
    }

    std::unique_ptr<Expression> try_parse(const int precedence = 0) {
        const auto start = save();
        if (auto expr = NodeParser<Expression>::parse(*this, precedence)) {
            if (!m_ctx.syntax_errors().empty() &&
                m_ctx.syntax_errors().back().token_num < m_current_token) {
                m_ctx.syntax_errors().pop_back();
            }
            return expr;
        }
        restore(start);
        return nullptr;
    }

    template <typename T>
    bool parse_into(Parser& ctx, T& destination) {
        auto res = ctx.try_parse<T>();
        if (!res) { return false; }
        destination = *res;
        return true;
    }

    template <typename T>
    bool parse_into(Parser& ctx, std::unique_ptr<T>& destination) {
        auto res = ctx.try_parse<T>();
        if (!res) { return false; }
        destination = std::move(res);
        return true;
    }
};

Program<type::TypeID> parse(std::vector<Token> tokens, CompilationContext& ctx);
}  // namespace ast

template <>
struct ast::NodeParser<type::ast::Type> {
    static std::optional<type::ast::Type> parse(Parser& ctx) {
        // clang-format off
        static const std::map<TokenType, type::BuiltinType> built_in_types = {
            {TokenType::I64, type::BuiltinType::I64},
            {TokenType::I32, type::BuiltinType::I32},
            {TokenType::I16, type::BuiltinType::I16},
            {TokenType::I8, type::BuiltinType::I8},
            {TokenType::BOOL, type::BuiltinType::BOOLEAN},
            {TokenType::VOID, type::BuiltinType::UNIT},
        };
        // clang-format on

        if (const auto token = ctx.peek(); token.type == TokenType::IDENTIFIER) {
            ctx.consume(1);
            return type::ast::Type{AtomIdentifier{std::get<std::string>(token.data)}};
        }

        if (const auto it = built_in_types.find(ctx.peek().type);
            it != built_in_types.end()) {
            ctx.consume(1);
            return type::ast::Type{it->second};
        }

        return std::nullopt;
    }
};

template <>
struct ast::NodeParser<AtomIdentifier> {
    static std::unique_ptr<AtomIdentifier> parse(Parser& ctx) {
        auto token = ctx.peek();
        if (!ctx.expect(TokenType::IDENTIFIER)) { return nullptr; }
        return std::make_unique<AtomIdentifier>(
            std::move(std::get<std::string>(token.data))
        );
    }
};

template <>
struct ast::NodeParser<AtomIntegerLiteral> {
    static std::unique_ptr<AtomIntegerLiteral> parse(Parser& ctx) {
        const auto token = ctx.peek();
        if (!ctx.expect(TokenType::INTEGER_LITERAL)) { return nullptr; }

        const auto value = lib::parse<std::int64_t>(std::get<std::string>(token.data));

        if (!value.has_some()) {
            ctx.add_error(
                "Invalid integer literal: \'" + token.to_string() + '\'', false
            );
            return nullptr;
        }

        return std::make_unique<AtomIntegerLiteral>(value.get());
    }
};

template <>
struct ast::NodeParser<AtomBooleanLiteral> {
    static std::unique_ptr<AtomBooleanLiteral> parse(Parser& ctx) {
        const auto token = ctx.peek();
        if (!ctx.match_any(TokenType::FALSE, TokenType::TRUE)) { return nullptr; }
        switch (token.type) {
            case TokenType::FALSE:
                ctx.consume(1);
                return std::make_unique<AtomBooleanLiteral>(false);
            case TokenType::TRUE:
                ctx.consume(1);
                return std::make_unique<AtomBooleanLiteral>(true);
            default:
                return nullptr;
                /// unreachable
        }
    }
};

template <>
struct ast::NodeParser<ast::BinaryOperator> {
    static std::optional<BinaryOperator> parse(Parser& ctx) {
        static const std::map<TokenType, BinaryOperator> mapping = {
            {TokenType::PLUS, BinaryOperator::PLUS},
            {TokenType::MINUS, BinaryOperator::MINUS},
            {TokenType::ASTERISK, BinaryOperator::TIMES},
            {TokenType::DIVIDE, BinaryOperator::DIVIDE},
            {TokenType::EQUALS_EQUALS, BinaryOperator::EQUAL},
            {TokenType::NOT_EQUALS, BinaryOperator::NOT_EQUAL},
            {TokenType::LESS_THAN, BinaryOperator::LESS},
            {TokenType::LESS_EQUAL_THAN, BinaryOperator::LESS_EQUAL},
            {TokenType::GREATER_THAN, BinaryOperator::GREATER},
            {TokenType::GREATER_EQUAL_THAN, BinaryOperator::GREATER_EQUAL}
        };
        const auto token = ctx.peek();
        if (const auto it = mapping.find(token.type); it != mapping.end()) {
            ctx.consume(1);
            return it->second;
        }
        return std::nullopt;
    }
};

template <>
struct ast::NodeParser<ast::UnaryOperator> {
    static std::optional<UnaryOperator> parse(Parser& ctx) {
        static const std::map<TokenType, UnaryOperator> mapping = {
            {TokenType::MINUS, UnaryOperator::MINUS},
            {TokenType::LOGICAL_NOT, UnaryOperator::NOT}
        };
        const auto token = ctx.peek();
        if (const auto it = mapping.find(token.type); it != mapping.end()) {
            ctx.consume(1);
            return it->second;
        }
        return std::nullopt;
    }
};

template <>
struct ast::NodeParser<ast::PrimaryExpression> {
    static std::unique_ptr<PrimaryExpression> parse(Parser& ctx) {
        if (ctx.match(TokenType::IDENTIFIER) && ctx.match(TokenType::PAREN_START, 1)) {
            if (auto call_expr = ctx.try_parse<CallExpression>()) { return call_expr; }
        }
        if (ctx.match_any(
                TokenType::IDENTIFIER, TokenType::INTEGER_LITERAL, TokenType::TRUE,
                TokenType::FALSE
            )) {
            if (auto atom_expr = ctx.try_parse<AtomExpression>()) { return atom_expr; }
        }
        if (ctx.match(TokenType::PAREN_START)) {
            if (auto paren_expr = ctx.try_parse<ParenExpression>()) { return paren_expr; }
            return nullptr;
        }
        if (auto unary_expr = ctx.try_parse<UnaryExpression>()) { return unary_expr; }

        return nullptr;
    }
};

template <>
struct ast::NodeParser<ast::AtomExpression> {
    static std::unique_ptr<AtomExpression> parse(Parser& ctx) {
        if (auto ident = ctx.try_parse<AtomIdentifier>()) {
            return std::make_unique<AtomExpression>(std::move(ident));
        }
        if (auto int_literal = ctx.try_parse<AtomIntegerLiteral>()) {
            return std::make_unique<AtomExpression>(std::move(int_literal));
        }
        if (auto bool_literal = ctx.try_parse<AtomBooleanLiteral>()) {
            return std::make_unique<AtomExpression>(std::move(bool_literal));
        }

        return nullptr;
    }
};

template <>
struct ast::NodeParser<ast::ParenExpression> {
    static std::unique_ptr<ParenExpression> parse(Parser& ctx) {
        auto paren_expr = std::make_unique<ParenExpression>();
        if (!ctx.expect(TokenType::PAREN_START)) {
            ctx.add_error("Expected opening parenthesis");
            return nullptr;
        }
        if (!ctx.parse_into<Expression>(ctx, paren_expr->expression)) { return nullptr; }
        if (!ctx.expect(TokenType::PAREN_END)) {
            ctx.add_error("Expected closing parenthesis");
            return nullptr;
        }
        return paren_expr;
    }
};

template <>
struct ast::NodeParser<ast::UnaryExpression> {
    static std::unique_ptr<UnaryExpression> parse(Parser& ctx) {
        auto unary_expr = std::make_unique<UnaryExpression>();
        if (!ctx.parse_into<UnaryOperator>(ctx, unary_expr->op)) { return nullptr; }
        if (!ctx.parse_into<PrimaryExpression>(ctx, unary_expr->expression)) {
            return nullptr;
        }
        return unary_expr;
    }
};

template <>
struct ast::NodeParser<ast::CallExpression> {
    static std::unique_ptr<CallExpression> parse(Parser& ctx) {
        auto call_expr = std::make_unique<CallExpression>();
        if (!ctx.parse_into<AtomIdentifier>(ctx, call_expr->function)) { return nullptr; }
        if (!ctx.expect(TokenType::PAREN_START)) { return nullptr; }
        while (auto arg = ctx.try_parse<Expression>()) {
            call_expr->arguments.push_back(std::move(arg));
            if (!ctx.expect(TokenType::COMMA)) { break; }
            /// closing paren after a comma - invalid
            if (ctx.match(TokenType::PAREN_END)) {
                ctx.add_error("Misplaced comma");
                return nullptr;
            }
        }
        if (!ctx.expect(TokenType::PAREN_END)) { return nullptr; }
        return call_expr;
    }
};

inline std::unique_ptr<ast::Expression> ast::NodeParser<ast::Expression>::parse(
    Parser& ctx, const int min_precedence
) {
    std::unique_ptr<Expression> result;
    if (result = ctx.try_parse<PrimaryExpression>(); !result) { return nullptr; }

    while (true) {
        const auto start = ctx.save();
        auto bin_op = ctx.try_parse<BinaryOperator>();
        if (!bin_op || get_precedence(*bin_op) <= min_precedence) {
            ctx.restore(start);
            break;
        }
        auto right = ctx.try_parse(get_precedence(*bin_op));
        if (!right) { return nullptr; }
        // result becomes the left side of the binary expression
        auto bin_expr = std::make_unique<BinaryExpression>(
            *bin_op, std::move(result), std::move(right)
        );
        result = std::move(bin_expr);
    }
    return result;
}

template <>
struct ast::NodeParser<ast::BlockStatement<type::ast::Type>> {
    static std::unique_ptr<BlockStatement<type::ast::Type>> parse(Parser& ctx) {
        auto block_statement = std::make_unique<BlockStatement<type::ast::Type>>();
        if (!ctx.expect(TokenType::CURLY_BRACE_START)) {
            const auto next_token = ctx.peek();
            ctx.add_error("Expected opening brace");
            return nullptr;
        }
        while (true) {
            if (ctx.match(TokenType::CURLY_BRACE_END)) { break; }
            /// match declaration starts
            if (ctx.match_any(TokenType::FN, TokenType::LET)) {
                if (auto decl = ctx.try_parse<Declaration<type::ast::Type>>()) {
                    block_statement->entries.emplace_back(std::move(decl));
                } else {
                    break;
                }
            } else if (auto statement = ctx.try_parse<Statement<type::ast::Type>>()) {
                block_statement->entries.emplace_back(std::move(statement));
            } else {
                break;
            }
        }
        if (!ctx.expect(TokenType::CURLY_BRACE_END)) { return nullptr; }
        return block_statement;
    }
};

template <>
struct ast::NodeParser<ast::AssignmentStatement<type::ast::Type>> {
    static std::unique_ptr<AssignmentStatement<type::ast::Type>> parse(Parser& ctx) {
        auto assignment_statement =
            std::make_unique<AssignmentStatement<type::ast::Type>>();
        if (!ctx.parse_into<AtomIdentifier>(ctx, assignment_statement->identifier)) {
            return nullptr;
        }
        if (!ctx.expect(TokenType::EQUALS)) { return nullptr; }
        if (!ctx.parse_into<Expression>(ctx, assignment_statement->expression)) {
            ctx.add_error("Expected expression");
            return nullptr;
        }
        if (!ctx.expect(TokenType::SEMICOLON)) { return nullptr; }
        return assignment_statement;
    }
};

template <>
struct ast::NodeParser<ast::IfStatement<type::ast::Type>> {
    static std::unique_ptr<IfStatement<type::ast::Type>> parse(Parser& ctx) {
        auto if_statement = std::make_unique<IfStatement<type::ast::Type>>();
        if (!ctx.expect(TokenType::IF, TokenType::PAREN_START)) { return nullptr; }

        if (!ctx.parse_into<Expression>(ctx, if_statement->condition)) { return nullptr; }
        if (!ctx.expect(TokenType::PAREN_END)) { return nullptr; }
        if (!ctx.parse_into<BlockStatement<type::ast::Type>>(
                ctx, if_statement->true_case
            )) {
            return nullptr;
        }
        if (ctx.expect(TokenType::ELSE)) {
            if (!ctx.parse_into<BlockStatement<type::ast::Type>>(
                    ctx, if_statement->false_case
                )) {
                return nullptr;
            }
            return if_statement;
        }
        if_statement->false_case = nullptr;
        return if_statement;
    }
};

template <>
struct ast::NodeParser<ast::WhileStatement<type::ast::Type>> {
    static std::unique_ptr<WhileStatement<type::ast::Type>> parse(Parser& ctx) {
        auto while_statement = std::make_unique<WhileStatement<type::ast::Type>>();
        if (!ctx.expect(TokenType::WHILE, TokenType::PAREN_START)) { return nullptr; }
        if (!ctx.parse_into<Expression>(ctx, while_statement->condition)) {
            return nullptr;
        }
        if (!ctx.expect(TokenType::PAREN_END)) { return nullptr; }
        if (!ctx.parse_into<BlockStatement<type::ast::Type>>(
                ctx, while_statement->block
            )) {
            return nullptr;
        }
        return while_statement;
    }
};

template <>
struct ast::NodeParser<ast::ReturnStatement<type::ast::Type>> {
    static std::unique_ptr<ReturnStatement<type::ast::Type>> parse(Parser& ctx) {
        auto return_statement = std::make_unique<ReturnStatement<type::ast::Type>>();
        if (!ctx.expect(TokenType::RETURN)) { return nullptr; }
        ctx.parse_into<Expression>(ctx, return_statement->expression);
        if (!ctx.expect(TokenType::SEMICOLON)) { return nullptr; }
        return return_statement;
    }
};

template <>
struct ast::NodeParser<ast::ExpressionStatement<type::ast::Type>> {
    static std::unique_ptr<ExpressionStatement<type::ast::Type>> parse(Parser& ctx) {
        auto expression_statement =
            std::make_unique<ExpressionStatement<type::ast::Type>>();
        if (!ctx.parse_into<Expression>(ctx, expression_statement->expression)) {
            return nullptr;
        }
        if (!ctx.expect(TokenType::SEMICOLON)) { return nullptr; }
        return expression_statement;
    }
};

template <>
struct ast::NodeParser<ast::VariableDeclaration<type::ast::Type>> {
    static std::unique_ptr<VariableDeclaration<type::ast::Type>> parse(Parser& ctx) {
        auto variable_declaration =
            std::make_unique<VariableDeclaration<type::ast::Type>>();
        if (!ctx.expect(TokenType::LET)) { return nullptr; }
        if (!ctx.parse_into<AtomIdentifier>(ctx, variable_declaration->name)) {
            ctx.add_error("Expected identifier");
            return nullptr;
        }
        if (ctx.match(TokenType::COLON)) {
            /// explicit type declaration
            ctx.consume(1);
            if (const auto type = ctx.try_parse<type::ast::Type>()) {
                variable_declaration->type = *type;
            } else {
                ctx.add_error("Expected type identifier");
                return nullptr;
            }
        } else {
            /// implicit type inference
            variable_declaration->type = type::BuiltinType::INFERRED;
        }
        if (ctx.expect(TokenType::SEMICOLON)) {
            variable_declaration->initializer = nullptr;
            return variable_declaration;
        }
        if (ctx.expect(TokenType::EQUALS)) {
            if (!ctx.parse_into<Expression>(ctx, variable_declaration->initializer)) {
                return nullptr;
            }
            if (!ctx.expect(TokenType::SEMICOLON)) {
                ctx.add_error(R"(Expected ';')");
                return nullptr;
            }
            return variable_declaration;
        }
        ctx.add_error(R"(Expected one of '=', ';')");
        return nullptr;
    }
};

template <>
struct ast::NodeParser<ast::FunctionParameter<type::ast::Type>> {
    static std::unique_ptr<FunctionParameter<type::ast::Type>> parse(Parser& ctx) {
        auto arg = std::make_unique<FunctionParameter<type::ast::Type>>();
        if (!ctx.parse_into<AtomIdentifier>(ctx, arg->name)) {
            ctx.add_error("Expected identifier");
            return nullptr;
        }
        if (!ctx.expect(TokenType::COLON)) {
            ctx.add_error("Expected ':' before type identifier");
            return nullptr;
        }
        if (!ctx.parse_into<type::ast::Type>(ctx, arg->type)) {
            ctx.add_error("Expected type");
            return nullptr;
        }
        return arg;
    }
};

template <>
struct ast::NodeParser<ast::FunctionDeclaration<type::ast::Type>> {
    static std::unique_ptr<FunctionDeclaration<type::ast::Type>> parse(Parser& ctx) {
        auto func_declaration = std::make_unique<FunctionDeclaration<type::ast::Type>>();
        if (!ctx.expect(TokenType::FN)) { return nullptr; }
        if (!ctx.parse_into<AtomIdentifier>(ctx, func_declaration->name)) {
            ctx.add_error("Expected identifier");
            return nullptr;
        }
        if (!ctx.expect(TokenType::PAREN_START)) { return nullptr; }

        // Function parameters
        while (ctx.peek().type != TokenType::PAREN_END) {
            if (auto arg = ctx.try_parse<FunctionParameter<type::ast::Type>>()) {
                func_declaration->arguments.emplace_back(std::move(arg));
            } else {
                return nullptr;
            }

            if (!ctx.expect(TokenType::COMMA)) { break; }
            // closing parenthesis after a comma - invalid
            if (ctx.match(TokenType::PAREN_END)) {
                ctx.add_error("Misplaced comma in parameter list");
                return nullptr;
            }
        }

        if (!ctx.expect(TokenType::PAREN_END)) { return nullptr; }
        if (ctx.expect(TokenType::ARROW)) {
            if (!ctx.parse_into<type::ast::Type>(ctx, func_declaration->return_type)) {
                ctx.add_error("Expected type");
                return nullptr;
            }
        } else {
            // implicit void return type
            func_declaration->return_type = type::BuiltinType::UNIT;
        }

        if (!ctx.parse_into<BlockStatement<type::ast::Type>>(
                ctx, func_declaration->body
            )) {
            return nullptr;
        }
        return func_declaration;
    }
};

template <>
struct ast::NodeParser<ast::StructField<type::ast::Type>> {
    static std::unique_ptr<StructField<type::ast::Type>> parse(Parser& ctx) {
        auto field = std::make_unique<StructField<type::ast::Type>>();
        if (!ctx.parse_into<AtomIdentifier>(ctx, field->name)) { return nullptr; }
        if (!ctx.expect(TokenType::COLON)) { return nullptr; }
        if (!ctx.parse_into<type::ast::Type>(ctx, field->type)) { return nullptr; }
        return field;
    }
};

template <>
struct ast::NodeParser<ast::StructDeclaration<type::ast::Type>> {
    static std::unique_ptr<StructDeclaration<type::ast::Type>> parse(Parser& ctx) {
        auto struct_declaration = std::make_unique<StructDeclaration<type::ast::Type>>();
        if (!ctx.expect(TokenType::STRUCT)) { return nullptr; }
        if (!ctx.parse_into<AtomIdentifier>(ctx, struct_declaration->name)) {
            ctx.add_error("Expected identifier");
            return nullptr;
        }

        /// Struct Fields
        if (ctx.match(TokenType::CURLY_BRACE_START)) {
            ctx.consume(1);

            bool had_preceding_comma{true};
            while (!ctx.match(TokenType::CURLY_BRACE_END)) {
                /// preceding comma flag starts off as true initially,
                /// beacuse the first field doesnt need it
                if (!had_preceding_comma) {
                    ctx.add_error("Expected \',\'");
                    return nullptr;
                }

                /// Reset the boolean flag for the next field
                had_preceding_comma = false;

                if (auto field = ctx.try_parse<StructField<type::ast::Type>>()) {
                    struct_declaration->fields.emplace_back(std::move(field));
                } else {
                    return nullptr;
                }

                /// Set boolean flag to true after successfully matching the comma
                if (ctx.match(TokenType::COMMA)) {
                    ctx.consume(1);
                    had_preceding_comma = true;
                }
            }
        }
        if (!ctx.expect(TokenType::CURLY_BRACE_END)) { return nullptr; }

        return struct_declaration;
    }
};

template <>
struct ast::NodeParser<ast::Declaration<type::ast::Type>> {
    static std::unique_ptr<Declaration<type::ast::Type>> parse(Parser& ctx) {
        switch (const auto token = ctx.peek(); token.type) {
            case TokenType::FN:
                return ctx.try_parse<FunctionDeclaration<type::ast::Type>>();

            case TokenType::LET:
                return ctx.try_parse<VariableDeclaration<type::ast::Type>>();

            case TokenType::STRUCT:
                return ctx.try_parse<StructDeclaration<type::ast::Type>>();

            default: {
                return nullptr;
            }
        }
    }
};

template <>
struct ast::NodeParser<ast::Statement<type::ast::Type>> {
    static std::unique_ptr<Statement<type::ast::Type>> parse(Parser& ctx) {
        switch (const auto token = ctx.peek(); token.type) {
            case TokenType::IF:
                return ctx.try_parse<IfStatement<type::ast::Type>>();

            case TokenType::WHILE:
                return ctx.try_parse<WhileStatement<type::ast::Type>>();

            case TokenType::RETURN:
                return ctx.try_parse<ReturnStatement<type::ast::Type>>();

            case TokenType::CURLY_BRACE_START:
                return ctx.try_parse<BlockStatement<type::ast::Type>>();

            case TokenType::IDENTIFIER: {
                if (ctx.match(TokenType::EQUALS, 1)) {
                    return ctx.try_parse<AssignmentStatement<type::ast::Type>>();
                }
            }
            default:
                return ctx.try_parse<ExpressionStatement<type::ast::Type>>();
        }
    }
};

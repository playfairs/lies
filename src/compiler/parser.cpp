#include "parser.hpp"
#include <iostream>

namespace lies {

Parser::Parser(Lexer& lexer)
    : lexer_(lexer) {
}

const Token& Parser::peek() const {
    return lexer_.peek();
}

Token Parser::consume() {
    Token token = lexer_.peek();
    lexer_.next_token();
    return token;
}

bool Parser::match(TokenKind kind, const std::string& text) {
    const Token& token = peek();
    if (token.kind == kind && token.text == text) {
        consume();
        return true;
    }
    return false;
}

bool Parser::expect(TokenKind kind, const std::string& text) {
    if (!match(kind, text)) {
        const Token& token = peek();
        std::cerr << "Expected '" << text << "' at " << token.line << ":" << token.column << " but found '" << token.text << "'\n";
        return false;
    }
    return true;
}

std::unique_ptr<TranslationUnit> Parser::parse_translation_unit() {
    auto unit = std::make_unique<TranslationUnit>();
    while (peek().kind != TokenKind::EndOfFile) {
        if (peek().kind == TokenKind::Keyword && peek().text == "fn") {
            auto fn = parse_function_decl();
            if (fn) {
                unit->declarations.push_back(std::move(fn));
            } else {
                return nullptr;
            }
        } else {
            std::cerr << "Unexpected token: " << peek().text << "\n";
            return nullptr;
        }
    }
    return unit;
}

std::unique_ptr<FunctionDecl> Parser::parse_function_decl() {
    if (!expect(TokenKind::Keyword, "fn")) {
        return nullptr;
    }

    Token name = consume();
    if (name.kind != TokenKind::Identifier) {
        std::cerr << "Expected function name at " << name.line << ":" << name.column << "\n";
        return nullptr;
    }

    if (!expect(TokenKind::Punctuation, "(")) {
        return nullptr;
    }

    auto fn = std::make_unique<FunctionDecl>();
    fn->name = name.text;

    while (!match(TokenKind::Punctuation, ")")) {
        auto param = std::make_unique<VariableDecl>();
        Token param_name = consume();
        if (param_name.kind != TokenKind::Identifier) {
            std::cerr << "Expected parameter name at " << param_name.line << ":" << param_name.column << "\n";
            return nullptr;
        }
        param->name = param_name.text;
        if (!expect(TokenKind::Punctuation, ":")) {
            return nullptr;
        }
        param->type = parse_type();
        if (!param->type) {
            return nullptr;
        }
        fn->params.push_back(std::move(param));
        if (!match(TokenKind::Punctuation, ",")) {
            break;
        }
    }

    if (match(TokenKind::Operator, "->")) {
        fn->return_type = parse_type();
        if (!fn->return_type) {
            return nullptr;
        }
    } else {
        fn->return_type = std::make_unique<TypeNode>();
        fn->return_type->name = "void";
    }

    if (!expect(TokenKind::Punctuation, "{")) {
        return nullptr;
    }

    fn->body = std::make_unique<BlockStmt>();
    while (!match(TokenKind::Punctuation, "}")) {
        auto stmt = parse_statement();
        if (!stmt) {
            return nullptr;
        }
        fn->body->statements.push_back(std::move(stmt));
    }

    return fn;
}

std::unique_ptr<Statement> Parser::parse_statement() {
    if (peek().kind == TokenKind::Keyword && peek().text == "let") {
        return parse_variable_decl();
    }
    if (peek().kind == TokenKind::Keyword && peek().text == "return") {
        return parse_return_statement();
    }

    return parse_expression_statement();
}

std::unique_ptr<Statement> Parser::parse_expression_statement() {
    auto expr = parse_expression();
    if (!expr) {
        return nullptr;
    }
    if (!expect(TokenKind::Punctuation, ";")) {
        return nullptr;
    }
    return std::make_unique<ExprStmt>(std::move(expr));
}

std::unique_ptr<Statement> Parser::parse_return_statement() {
    consume();
    auto stmt = std::make_unique<ReturnStmt>();
    if (!match(TokenKind::Punctuation, ";")) {
        stmt->value = parse_expression();
        if (!stmt->value) {
            return nullptr;
        }
        if (!expect(TokenKind::Punctuation, ";")) {
            return nullptr;
        }
    }
    return stmt;
}

std::unique_ptr<Statement> Parser::parse_variable_decl() {
    consume();
    auto decl = std::make_unique<VariableDecl>();
    decl->is_mutable = false;

    if (peek().kind == TokenKind::Keyword && peek().text == "mut") {
        decl->is_mutable = true;
        consume();
    }

    Token name = consume();
    if (name.kind != TokenKind::Identifier) {
        std::cerr << "Expected variable name at " << name.line << ":" << name.column << "\n";
        return nullptr;
    }
    decl->name = name.text;

    if (!expect(TokenKind::Punctuation, ":")) {
        return nullptr;
    }

    decl->type = parse_type();
    if (!decl->type) {
        return nullptr;
    }

    if (!expect(TokenKind::Operator, "=")) {
        return nullptr;
    }

    decl->initializer = parse_expression();
    if (!decl->initializer) {
        return nullptr;
    }

    if (!expect(TokenKind::Punctuation, ";")) {
        return nullptr;
    }

    return decl;
}

std::unique_ptr<Expression> Parser::parse_expression() {
    return parse_assignment();
}

std::unique_ptr<Expression> Parser::parse_assignment() {
    auto left = parse_logical_or();
    if (!left) {
        return nullptr;
    }

    if (peek().kind == TokenKind::Operator && peek().text == "=") {
        consume();
        auto right = parse_assignment();
        if (!right) {
            return nullptr;
        }
        auto expr = std::make_unique<BinaryExpr>();
        expr->op = "=";
        expr->left = std::move(left);
        expr->right = std::move(right);
        return expr;
    }

    return left;
}

std::unique_ptr<Expression> Parser::parse_logical_or() {
    auto expr = parse_logical_and();
    while (peek().kind == TokenKind::Operator && peek().text == "||") {
        Token op = consume();
        auto right = parse_logical_and();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_logical_and() {
    auto expr = parse_equality();
    while (peek().kind == TokenKind::Operator && peek().text == "&&") {
        Token op = consume();
        auto right = parse_equality();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_equality() {
    auto expr = parse_relational();
    while (peek().kind == TokenKind::Operator && (peek().text == "==" || peek().text == "!=")) {
        Token op = consume();
        auto right = parse_relational();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_relational() {
    auto expr = parse_additive();
    while (peek().kind == TokenKind::Operator && (peek().text == "<" || peek().text == "<=" || peek().text == ">" || peek().text == ">=")) {
        Token op = consume();
        auto right = parse_additive();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_additive() {
    auto expr = parse_multiplicative();
    while (peek().kind == TokenKind::Operator && (peek().text == "+" || peek().text == "-")) {
        Token op = consume();
        auto right = parse_multiplicative();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_multiplicative() {
    auto expr = parse_unary();
    while (peek().kind == TokenKind::Operator && (peek().text == "*" || peek().text == "/" || peek().text == "%")) {
        Token op = consume();
        auto right = parse_unary();
        auto node = std::make_unique<BinaryExpr>();
        node->op = op.text;
        node->left = std::move(expr);
        node->right = std::move(right);
        expr = std::move(node);
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_unary() {
    if (peek().kind == TokenKind::Operator && (peek().text == "+" || peek().text == "-" || peek().text == "!" || peek().text == "*" || peek().text == "&")) {
        Token op = consume();
        auto operand = parse_unary();
        auto node = std::make_unique<UnaryExpr>(op.text, std::move(operand), SourceLocation{op.line, op.column});
        return node;
    }
    return parse_postfix();
}

std::unique_ptr<Expression> Parser::parse_postfix() {
    auto expr = parse_primary();
    while (true) {
        if (match(TokenKind::Punctuation, "(")) {
            std::vector<std::unique_ptr<Expression>> args;
            if (!match(TokenKind::Punctuation, ")")) {
                do {
                    auto arg = parse_expression();
                    if (!arg) {
                        return nullptr;
                    }
                    args.push_back(std::move(arg));
                } while (match(TokenKind::Punctuation, ","));
                if (!expect(TokenKind::Punctuation, ")")) {
                    return nullptr;
                }
            }
            expr = std::make_unique<CallExpr>(std::move(expr), std::move(args), expr->location);
            continue;
        }
        break;
    }
    return expr;
}

std::unique_ptr<Expression> Parser::parse_primary() {
    if (peek().kind == TokenKind::IntegerLiteral) {
        Token value = consume();
        auto literal = std::make_unique<IntegerLiteralExpr>(std::stoll(value.text), SourceLocation{value.line, value.column});
        return literal;
    }

    if (peek().kind == TokenKind::Identifier) {
        Token identifier = consume();
        auto expr = std::make_unique<IdentifierExpr>(identifier.text, SourceLocation{identifier.line, identifier.column});
        return expr;
    }

    if (match(TokenKind::Punctuation, "(")) {
        auto expr = parse_expression();
        if (!expect(TokenKind::Punctuation, ")")) {
            return nullptr;
        }
        return expr;
    }

    std::cerr << "Unexpected expression token: " << peek().text << "\n";
    return nullptr;
}

std::unique_ptr<TypeNode> Parser::parse_type() {
    if (peek().kind == TokenKind::Identifier) {
        Token name = consume();
        auto type = std::make_unique<TypeNode>();
        type->name = name.text;
        return type;
    }
    std::cerr << "Expected type name at " << peek().line << ":" << peek().column << "\n";
    return nullptr;
}

}

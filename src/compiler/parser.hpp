#pragma once

#include "ast.hpp"
#include "lexer.hpp"
#include <memory>

namespace lies {

class Parser {
public:
    explicit Parser(Lexer& lexer);
    std::unique_ptr<TranslationUnit> parse_translation_unit();

private:
    const Token& peek() const;
    Token consume();
    bool match(TokenKind kind, const std::string& text);
    bool expect(TokenKind kind, const std::string& text);

    std::unique_ptr<FunctionDecl> parse_function_decl();
    std::unique_ptr<Statement> parse_statement();
    std::unique_ptr<Statement> parse_variable_decl();
    std::unique_ptr<Statement> parse_return_statement();
    std::unique_ptr<Statement> parse_expression_statement();
    std::unique_ptr<Expression> parse_expression();
    std::unique_ptr<Expression> parse_assignment();
    std::unique_ptr<Expression> parse_logical_or();
    std::unique_ptr<Expression> parse_logical_and();
    std::unique_ptr<Expression> parse_equality();
    std::unique_ptr<Expression> parse_relational();
    std::unique_ptr<Expression> parse_additive();
    std::unique_ptr<Expression> parse_multiplicative();
    std::unique_ptr<Expression> parse_unary();
    std::unique_ptr<Expression> parse_postfix();
    std::unique_ptr<Expression> parse_primary();
    std::unique_ptr<TypeNode> parse_type();

    Lexer& lexer_;
};

}

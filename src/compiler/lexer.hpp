#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace lies {

enum class TokenKind {
    EndOfFile,
    Identifier,
    IntegerLiteral,
    StringLiteral,
    CharLiteral,
    Keyword,
    Operator,
    Punctuation,
    Unknown,
};

struct Token {
    TokenKind kind;
    std::string text;
    size_t line;
    size_t column;
};

class Lexer {
public:
    explicit Lexer(const std::string& source);
    Token next_token();
    const Token& peek() const;

private:
    void skip_whitespace_and_comments();
    Token lex_number();
    Token lex_identifier_or_keyword();
    Token lex_string();
    Token lex_char();
    Token lex_operator_or_punctuation();

    const std::string source_;
    size_t index_ = 0;
    size_t line_ = 1;
    size_t column_ = 1;
    Token current_token_;
};

}

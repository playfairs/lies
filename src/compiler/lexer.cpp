#include "lexer.hpp"
#include <cctype>

namespace lies {

static bool is_identifier_start(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

static bool is_identifier_continue(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

Lexer::Lexer(const std::string& source)
    : source_(source) {
    current_token_ = next_token();
}

const Token& Lexer::peek() const {
    return current_token_;
}

Token Lexer::next_token() {
    skip_whitespace_and_comments();
    if (index_ >= source_.size()) {
        current_token_ = {TokenKind::EndOfFile, "", line_, column_};
        return current_token_;
    }

    char c = source_[index_];
    if (std::isdigit(static_cast<unsigned char>(c))) {
        current_token_ = lex_number();
        return current_token_;
    }

    if (is_identifier_start(c)) {
        current_token_ = lex_identifier_or_keyword();
        return current_token_;
    }

    if (c == '"') {
        current_token_ = lex_string();
        return current_token_;
    }

    if (c == '\'') {
        current_token_ = lex_char();
        return current_token_;
    }

    current_token_ = lex_operator_or_punctuation();
    return current_token_;
}

void Lexer::skip_whitespace_and_comments() {
    while (index_ < source_.size()) {
        char c = source_[index_];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (c == '\n') {
                line_++;
                column_ = 1;
            } else {
                column_++;
            }
            index_++;
            continue;
        }

        if (c == '/' && index_ + 1 < source_.size()) {
            char next = source_[index_ + 1];
            if (next == '/') {
                index_ += 2;
                column_ += 2;
                while (index_ < source_.size() && source_[index_] != '\n') {
                    index_++;
                    column_++;
                }
                continue;
            }
            if (next == '*') {
                index_ += 2;
                column_ += 2;
                while (index_ + 1 < source_.size() && !(source_[index_] == '*' && source_[index_ + 1] == '/')) {
                    if (source_[index_] == '\n') {
                        line_++;
                        column_ = 1;
                    } else {
                        column_++;
                    }
                    index_++;
                }
                if (index_ + 1 < source_.size()) {
                    index_ += 2;
                    column_ += 2;
                }
                continue;
            }
        }

        break;
    }
}

Token Lexer::lex_number() {
    size_t start = index_;
    size_t start_column = column_;
    while (index_ < source_.size() && std::isdigit(static_cast<unsigned char>(source_[index_]))) {
        index_++;
        column_++;
    }
    std::string text = source_.substr(start, index_ - start);
    return {TokenKind::IntegerLiteral, text, line_, start_column};
}

Token Lexer::lex_identifier_or_keyword() {
    size_t start = index_;
    size_t start_column = column_;
    while (index_ < source_.size() && is_identifier_continue(source_[index_])) {
        index_++;
        column_++;
    }
    std::string text = source_.substr(start, index_ - start);
    TokenKind kind = TokenKind::Identifier;
    if (text == "fn" || text == "let" || text == "mut" || text == "const" || text == "pub" || text == "if" ||
        text == "else" || text == "while" || text == "for" || text == "loop" || text == "return" || text == "struct" ||
        text == "enum" || text == "union" || text == "match" || text == "module" || text == "import" || text == "comptime" ||
        text == "extern" || text == "true" || text == "false" || text == "as" || text == "in") {
        kind = TokenKind::Keyword;
    }
    return {kind, text, line_, start_column};
}

Token Lexer::lex_string() {
    size_t start = index_;
    size_t start_column = column_;
    index_++;
    column_++;
    std::string value;
    while (index_ < source_.size() && source_[index_] != '"') {
        char c = source_[index_];
        if (c == '\\' && index_ + 1 < source_.size()) {
            index_++;
            column_++;
            char esc = source_[index_];
            switch (esc) {
                case 'n': value.push_back('\n'); break;
                case 't': value.push_back('\t'); break;
                case '\\': value.push_back('\\'); break;
                case '"': value.push_back('"'); break;
                default: value.push_back(esc); break;
            }
        } else {
            value.push_back(c);
        }
        index_++;
        column_++;
    }
    if (index_ < source_.size() && source_[index_] == '"') {
        index_++;
        column_++;
    }
    return {TokenKind::StringLiteral, value, line_, start_column};
}

Token Lexer::lex_char() {
    size_t start = index_;
    size_t start_column = column_;
    index_++;
    column_++;
    char value = '\0';
    if (index_ < source_.size()) {
        if (source_[index_] == '\\' && index_ + 1 < source_.size()) {
            index_++;
            column_++;
            value = source_[index_];
        } else {
            value = source_[index_];
        }
        index_++;
        column_++;
    }
    if (index_ < source_.size() && source_[index_] == '\'') {
        index_++;
        column_++;
    }
    return {TokenKind::CharLiteral, std::string(1, value), line_, start_column};
}

Token Lexer::lex_operator_or_punctuation() {
    size_t start = index_;
    size_t start_column = column_;
    char c = source_[index_];
    index_++;
    column_++;
    std::string text(1, c);

    if (index_ < source_.size()) {
        char next = source_[index_];
        if ((c == '=' && next == '=') || (c == '!' && next == '=') || (c == '<' && next == '=') ||
            (c == '>' && next == '=') || (c == '&' && next == '&') || (c == '|' && next == '|') ||
            (c == '-' && next == '>') || (c == ':' && next == ':') || (c == '<' && next == '<') ||
            (c == '>' && next == '>')) {
            text.push_back(next);
            index_++;
            column_++;
        }
    }

    TokenKind kind = TokenKind::Operator;
    if (text == ";" || text == "," || text == ":" || text == "(" || text == ")" || text == "{" ||
        text == "}" || text == "[" || text == "]") {
        kind = TokenKind::Punctuation;
    }

    return {kind, text, line_, start_column};
}

}

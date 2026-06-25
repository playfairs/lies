#pragma once

#include "ast.hpp"
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <variant>
#include <unordered_map>

namespace lies {

enum class TypeKind {
    Void,
    Bool,
    I32,
    I64,
    U32,
    U64,
    F32,
    F64,
    Char,
    Usize,
    Isize,
    Pointer,
    Function,
    UntypedInteger,
};

struct Type {
    explicit Type(TypeKind kind);
    virtual ~Type() = default;
    TypeKind kind;
    bool is_integer() const;
    bool is_floating() const;
    bool is_pointer() const;
    bool is_function() const;
    bool is_untyped_integer() const;
};

struct PointerType : Type {
    explicit PointerType(std::shared_ptr<Type> target);
    std::shared_ptr<Type> target;
};

struct FunctionType : Type {
    FunctionType(std::vector<std::shared_ptr<Type>> params, std::shared_ptr<Type> return_type);
    std::vector<std::shared_ptr<Type>> params;
    std::shared_ptr<Type> return_type;
};

struct Symbol {
    enum class Kind {
        Variable,
        Function,
    } kind;
    std::string name;
    std::shared_ptr<Type> type;
};

class Scope {
public:
    explicit Scope(std::shared_ptr<Scope> parent = nullptr);

    bool declare(const std::string& name, Symbol symbol);
    std::optional<Symbol> lookup(const std::string& name) const;

private:
    std::unordered_map<std::string, Symbol> symbols_;
    std::shared_ptr<Scope> parent_;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer();
    bool analyze(TranslationUnit& unit);

private:
    std::shared_ptr<Type> resolve_type(TypeNode* type_node);
    std::shared_ptr<Type> resolve_builtin_type(const std::string& name);
    bool analyze_declarations(TranslationUnit& unit);
    bool analyze_function(FunctionDecl* function);
    bool analyze_statement(Statement* stmt);
    bool analyze_expression(Expression* expr, std::shared_ptr<Type>& out_type);
    bool check_assignment(const std::shared_ptr<Type>& target, const std::shared_ptr<Type>& source);
    bool types_equal(const std::shared_ptr<Type>& a, const std::shared_ptr<Type>& b);

    std::shared_ptr<Scope> current_scope_;
    FunctionDecl* current_function_ = nullptr;
    std::vector<std::string> errors_;
};

}

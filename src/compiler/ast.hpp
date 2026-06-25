#pragma once

#include <memory>
#include <string>
#include <vector>

namespace lies {

struct SourceLocation {
    size_t line = 1;
    size_t column = 1;
};

enum class AstNodeKind {
    TranslationUnit,
    FunctionDecl,
    VariableDecl,
    ConstDecl,
    ReturnStmt,
    ExprStmt,
    BlockStmt,
    IdentifierExpr,
    IntegerLiteralExpr,
    BoolLiteralExpr,
    BinaryExpr,
    UnaryExpr,
    CallExpr,
    NamedType,
    PointerType,
};

struct Type;

struct ASTNode {
    explicit ASTNode(AstNodeKind kind, SourceLocation location = {})
        : kind(kind), location(location) {}
    virtual ~ASTNode() = default;
    AstNodeKind kind;
    SourceLocation location;
};

struct TypeNode : ASTNode {
    explicit TypeNode(std::string name = {}, SourceLocation location = {})
        : ASTNode(AstNodeKind::NamedType, location), name(std::move(name)) {}
    std::string name;
};

struct Expression : ASTNode {
    explicit Expression(AstNodeKind kind, SourceLocation location = {})
        : ASTNode(kind, location) {}
    std::shared_ptr<Type> resolved_type;
};

struct Statement : ASTNode {
    explicit Statement(AstNodeKind kind, SourceLocation location = {})
        : ASTNode(kind, location) {}
};

struct Declaration : ASTNode {
    explicit Declaration(AstNodeKind kind, SourceLocation location = {})
        : ASTNode(kind, location) {}
    bool is_pub = false;
};

struct TranslationUnit : ASTNode {
    TranslationUnit();
    std::vector<std::unique_ptr<Declaration>> declarations;
};

struct IdentifierExpr : Expression {
    IdentifierExpr(std::string name = {}, SourceLocation location = {})
        : Expression(AstNodeKind::IdentifierExpr, location), name(std::move(name)) {}
    std::string name;
};

struct IntegerLiteralExpr : Expression {
    IntegerLiteralExpr(int64_t value = 0, SourceLocation location = {});
    int64_t value;
};

struct BoolLiteralExpr : Expression {
    BoolLiteralExpr(bool value = false, SourceLocation location = {});
    bool value;
};

struct BinaryExpr : Expression {
    BinaryExpr(std::string op = {}, std::unique_ptr<Expression> left = nullptr, std::unique_ptr<Expression> right = nullptr, SourceLocation location = {});
    std::string op;
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
};

struct UnaryExpr : Expression {
    UnaryExpr(std::string op = {}, std::unique_ptr<Expression> operand = nullptr, SourceLocation location = {});
    std::string op;
    std::unique_ptr<Expression> operand;
};

struct CallExpr : Expression {
    CallExpr(std::unique_ptr<Expression> callee = nullptr, std::vector<std::unique_ptr<Expression>> arguments = {}, SourceLocation location = {});
    std::unique_ptr<Expression> callee;
    std::vector<std::unique_ptr<Expression>> arguments;
};

struct VariableDecl : Statement {
    VariableDecl(std::string name = {}, std::unique_ptr<TypeNode> type = nullptr, std::unique_ptr<Expression> initializer = nullptr, bool is_mutable = false, SourceLocation location = {});
    std::string name;
    std::unique_ptr<TypeNode> type;
    std::unique_ptr<Expression> initializer;
    bool is_mutable = false;
};

struct ReturnStmt : Statement {
    ReturnStmt(std::unique_ptr<Expression> value = nullptr, SourceLocation location = {});
    std::unique_ptr<Expression> value;
};

struct ExprStmt : Statement {
    ExprStmt(std::unique_ptr<Expression> expression = nullptr, SourceLocation location = {});
    std::unique_ptr<Expression> expression;
};

struct BlockStmt : Statement {
    BlockStmt(SourceLocation location = {});
    std::vector<std::unique_ptr<Statement>> statements;
};

struct FunctionDecl : Declaration {
    FunctionDecl(std::string name = {}, std::unique_ptr<TypeNode> return_type = nullptr, SourceLocation location = {});
    std::string name;
    std::unique_ptr<TypeNode> return_type;
    std::vector<std::unique_ptr<VariableDecl>> params;
    std::unique_ptr<BlockStmt> body;
};

void print_ast(const TranslationUnit& unit, int indent = 0);

}

#include "ast.hpp"
#include <iostream>

namespace lies {

TranslationUnit::TranslationUnit()
    : ASTNode(AstNodeKind::TranslationUnit) {}

IntegerLiteralExpr::IntegerLiteralExpr(int64_t value, SourceLocation location)
    : Expression(AstNodeKind::IntegerLiteralExpr, location), value(value) {}

BoolLiteralExpr::BoolLiteralExpr(bool value, SourceLocation location)
    : Expression(AstNodeKind::BoolLiteralExpr, location), value(value) {}

BinaryExpr::BinaryExpr(std::string op, std::unique_ptr<Expression> left, std::unique_ptr<Expression> right, SourceLocation location)
    : Expression(AstNodeKind::BinaryExpr, location), op(std::move(op)), left(std::move(left)), right(std::move(right)) {}

UnaryExpr::UnaryExpr(std::string op, std::unique_ptr<Expression> operand, SourceLocation location)
    : Expression(AstNodeKind::UnaryExpr, location), op(std::move(op)), operand(std::move(operand)) {}

CallExpr::CallExpr(std::unique_ptr<Expression> callee, std::vector<std::unique_ptr<Expression>> arguments, SourceLocation location)
    : Expression(AstNodeKind::CallExpr, location), callee(std::move(callee)), arguments(std::move(arguments)) {}

VariableDecl::VariableDecl(std::string name, std::unique_ptr<TypeNode> type, std::unique_ptr<Expression> initializer, bool is_mutable, SourceLocation location)
    : Statement(AstNodeKind::VariableDecl, location), name(std::move(name)), type(std::move(type)), initializer(std::move(initializer)), is_mutable(is_mutable) {}

ReturnStmt::ReturnStmt(std::unique_ptr<Expression> value, SourceLocation location)
    : Statement(AstNodeKind::ReturnStmt, location), value(std::move(value)) {}

ExprStmt::ExprStmt(std::unique_ptr<Expression> expression, SourceLocation location)
    : Statement(AstNodeKind::ExprStmt, location), expression(std::move(expression)) {}

BlockStmt::BlockStmt(SourceLocation location)
    : Statement(AstNodeKind::BlockStmt, location) {}

FunctionDecl::FunctionDecl(std::string name, std::unique_ptr<TypeNode> return_type, SourceLocation location)
    : Declaration(AstNodeKind::FunctionDecl, location), name(std::move(name)), return_type(std::move(return_type)), body(std::make_unique<BlockStmt>()) {}

static void print_indent(int indent) {
    for (int i = 0; i < indent; ++i) {
        std::cout << "  ";
    }
}

static void print_expression(const Expression* expr, int indent);

void print_ast(const TranslationUnit& unit, int indent) {
    print_indent(indent);
    std::cout << "TranslationUnit\n";
    for (const auto& decl : unit.declarations) {
        if (auto fn = dynamic_cast<FunctionDecl*>(decl.get())) {
            print_indent(indent + 1);
            std::cout << "FunctionDecl " << fn->name << "\n";
            for (const auto& param : fn->params) {
                print_indent(indent + 2);
                std::cout << "Param " << param->name << ": " << param->type->name << "\n";
            }
            print_indent(indent + 2);
            std::cout << "Return: " << fn->return_type->name << "\n";
            for (const auto& stmt : fn->body->statements) {
                if (auto var = dynamic_cast<VariableDecl*>(stmt.get())) {
                    print_indent(indent + 2);
                    std::cout << "VarDecl " << var->name << " : " << var->type->name << "\n";
                    if (var->initializer) {
                        print_expression(var->initializer.get(), indent + 3);
                    }
                } else if (auto ret = dynamic_cast<ReturnStmt*>(stmt.get())) {
                    print_indent(indent + 2);
                    std::cout << "ReturnStmt\n";
                    if (ret->value) {
                        print_expression(ret->value.get(), indent + 3);
                    }
                } else if (auto expr = dynamic_cast<ExprStmt*>(stmt.get())) {
                    print_indent(indent + 2);
                    std::cout << "ExpressionStmt\n";
                    print_expression(expr->expression.get(), indent + 3);
                }
            }
        }
    }
}

static void print_expression(const Expression* expr, int indent) {
    if (auto lit = dynamic_cast<const IntegerLiteralExpr*>(expr)) {
        print_indent(indent);
        std::cout << "IntegerLiteral " << lit->value << "\n";
        return;
    }
    if (auto ident = dynamic_cast<const IdentifierExpr*>(expr)) {
        print_indent(indent);
        std::cout << "Identifier " << ident->name << "\n";
        return;
    }
    if (auto bin = dynamic_cast<const BinaryExpr*>(expr)) {
        print_indent(indent);
        std::cout << "BinaryExpr " << bin->op << "\n";
        if (bin->left) {
            print_expression(bin->left.get(), indent + 1);
        }
        if (bin->right) {
            print_expression(bin->right.get(), indent + 1);
        }
        return;
    }
    print_indent(indent);
    std::cout << "<unknown expression>\n";
}

}

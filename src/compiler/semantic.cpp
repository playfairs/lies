#include "semantic.hpp"
#include <iostream>

namespace lies {

Type::Type(TypeKind kind)
    : kind(kind) {}

bool Type::is_integer() const {
    return kind == TypeKind::I32 || kind == TypeKind::I64 || kind == TypeKind::U32 || kind == TypeKind::U64 || kind == TypeKind::Isize || kind == TypeKind::Usize || kind == TypeKind::UntypedInteger;
}

bool Type::is_floating() const {
    return kind == TypeKind::F32 || kind == TypeKind::F64;
}

bool Type::is_pointer() const {
    return kind == TypeKind::Pointer;
}

bool Type::is_function() const {
    return kind == TypeKind::Function;
}

bool Type::is_untyped_integer() const {
    return kind == TypeKind::UntypedInteger;
}

PointerType::PointerType(std::shared_ptr<Type> target)
    : Type(TypeKind::Pointer), target(std::move(target)) {}

FunctionType::FunctionType(std::vector<std::shared_ptr<Type>> params, std::shared_ptr<Type> return_type)
    : Type(TypeKind::Function), params(std::move(params)), return_type(std::move(return_type)) {}

Scope::Scope(std::shared_ptr<Scope> parent)
    : parent_(std::move(parent)) {}

bool Scope::declare(const std::string& name, Symbol symbol) {
    if (symbols_.find(name) != symbols_.end()) {
        return false;
    }
    symbols_.emplace(name, std::move(symbol));
    return true;
}

std::optional<Symbol> Scope::lookup(const std::string& name) const {
    auto it = symbols_.find(name);
    if (it != symbols_.end()) {
        return it->second;
    }
    if (parent_) {
        return parent_->lookup(name);
    }
    return std::nullopt;
}

SemanticAnalyzer::SemanticAnalyzer() {
    current_scope_ = std::make_shared<Scope>(nullptr);
}

bool SemanticAnalyzer::analyze(TranslationUnit& unit) {
    current_function_ = nullptr;
    if (!analyze_declarations(unit)) {
        for (auto& error : errors_) {
            std::cerr << "Semantic error: " << error << "\n";
        }
        return false;
    }
    return true;
}

std::shared_ptr<Type> SemanticAnalyzer::resolve_type(TypeNode* type_node) {
    if (!type_node) {
        return nullptr;
    }
    return resolve_builtin_type(type_node->name);
}

std::shared_ptr<Type> SemanticAnalyzer::resolve_builtin_type(const std::string& name) {
    if (name == "i32") return std::make_shared<Type>(TypeKind::I32);
    if (name == "i64") return std::make_shared<Type>(TypeKind::I64);
    if (name == "u32") return std::make_shared<Type>(TypeKind::U32);
    if (name == "u64") return std::make_shared<Type>(TypeKind::U64);
    if (name == "f32") return std::make_shared<Type>(TypeKind::F32);
    if (name == "f64") return std::make_shared<Type>(TypeKind::F64);
    if (name == "bool") return std::make_shared<Type>(TypeKind::Bool);
    if (name == "char") return std::make_shared<Type>(TypeKind::Char);
    if (name == "usize") return std::make_shared<Type>(TypeKind::Usize);
    if (name == "isize") return std::make_shared<Type>(TypeKind::Isize);
    if (name == "void") return std::make_shared<Type>(TypeKind::Void);
    return nullptr;
}

bool SemanticAnalyzer::analyze_declarations(TranslationUnit& unit) {
    for (auto& decl : unit.declarations) {
        if (auto fn = dynamic_cast<FunctionDecl*>(decl.get())) {
            auto return_type = resolve_type(fn->return_type.get());
            if (!return_type) {
                errors_.push_back("Unknown return type for function '" + fn->name + "'");
                return false;
            }
            std::vector<std::shared_ptr<Type>> param_types;
            for (auto& param : fn->params) {
                auto param_type = resolve_type(param->type.get());
                if (!param_type) {
                    errors_.push_back("Unknown type for parameter '" + param->name + "' in function '" + fn->name + "'");
                    return false;
                }
                param_types.push_back(param_type);
            }

            Symbol symbol;
            symbol.kind = Symbol::Kind::Function;
            symbol.name = fn->name;
            symbol.type = std::make_shared<FunctionType>(param_types, return_type);
            if (!current_scope_->declare(fn->name, symbol)) {
                errors_.push_back("Duplicate function declaration: '" + fn->name + "'");
                return false;
            }
        } else {
            errors_.push_back("Unsupported top-level declaration");
            return false;
        }
    }

    for (auto& decl : unit.declarations) {
        if (auto fn = dynamic_cast<FunctionDecl*>(decl.get())) {
            if (!analyze_function(fn)) {
                return false;
            }
        }
    }
    return true;
}

bool SemanticAnalyzer::analyze_function(FunctionDecl* function) {
    auto previous_scope = current_scope_;
    current_scope_ = std::make_shared<Scope>(previous_scope);
    current_function_ = function;

    for (auto& param : function->params) {
        auto param_type = resolve_type(param->type.get());
        if (!param_type) {
            errors_.push_back("Unknown parameter type for '" + param->name + "' in function '" + function->name + "'");
            current_scope_ = previous_scope;
            return false;
        }
        Symbol symbol;
        symbol.kind = Symbol::Kind::Variable;
        symbol.name = param->name;
        symbol.type = param_type;
        if (!current_scope_->declare(param->name, symbol)) {
            errors_.push_back("Duplicate parameter name '" + param->name + "' in function '" + function->name + "'");
            current_scope_ = previous_scope;
            return false;
        }
    }

    for (auto& stmt : function->body->statements) {
        if (!analyze_statement(stmt.get())) {
            current_scope_ = previous_scope;
            return false;
        }
    }

    current_scope_ = previous_scope;
    current_function_ = nullptr;
    return true;
}

bool SemanticAnalyzer::analyze_statement(Statement* stmt) {
    if (auto decl = dynamic_cast<VariableDecl*>(stmt)) {
        auto var_type = resolve_type(decl->type.get());
        if (!var_type) {
            errors_.push_back("Unknown variable type for '" + decl->name + "'");
            return false;
        }
        std::shared_ptr<Type> expr_type;
        if (!analyze_expression(decl->initializer.get(), expr_type)) {
            return false;
        }
        if (!check_assignment(var_type, expr_type)) {
            errors_.push_back("Type mismatch for variable '" + decl->name + "'");
            return false;
        }
        Symbol symbol;
        symbol.kind = Symbol::Kind::Variable;
        symbol.name = decl->name;
        symbol.type = var_type;
        if (!current_scope_->declare(decl->name, symbol)) {
            errors_.push_back("Duplicate variable declaration: '" + decl->name + "'");
            return false;
        }
        return true;
    }
    if (auto ret = dynamic_cast<ReturnStmt*>(stmt)) {
        std::shared_ptr<Type> expr_type;
        if (ret->value) {
            if (!analyze_expression(ret->value.get(), expr_type)) {
                return false;
            }
        } else {
            expr_type = std::make_shared<Type>(TypeKind::Void);
        }
        auto return_type = resolve_type(current_function_->return_type.get());
        if (!return_type) {
            errors_.push_back("Invalid current function return type");
            return false;
        }
        if (!check_assignment(return_type, expr_type)) {
            errors_.push_back("Return type mismatch in function '" + current_function_->name + "'");
            return false;
        }
        return true;
    }
    if (auto expr_stmt = dynamic_cast<ExprStmt*>(stmt)) {
        std::shared_ptr<Type> expr_type;
        return analyze_expression(expr_stmt->expression.get(), expr_type);
    }
    if (auto block = dynamic_cast<BlockStmt*>(stmt)) {
        auto previous_scope = current_scope_;
        current_scope_ = std::make_shared<Scope>(previous_scope);
        for (auto& nested : block->statements) {
            if (!analyze_statement(nested.get())) {
                current_scope_ = previous_scope;
                return false;
            }
        }
        current_scope_ = previous_scope;
        return true;
    }

    errors_.push_back("Unsupported statement type");
    return false;
}

bool SemanticAnalyzer::analyze_expression(Expression* expr, std::shared_ptr<Type>& out_type) {
    if (auto ident = dynamic_cast<IdentifierExpr*>(expr)) {
        auto symbol = current_scope_->lookup(ident->name);
        if (!symbol) {
            errors_.push_back("Undefined identifier '" + ident->name + "'");
            return false;
        }
        out_type = symbol->type;
        ident->resolved_type = out_type;
        return true;
    }
    if (auto literal = dynamic_cast<IntegerLiteralExpr*>(expr)) {
        out_type = std::make_shared<Type>(TypeKind::UntypedInteger);
        literal->resolved_type = out_type;
        return true;
    }
    if (auto literal = dynamic_cast<BoolLiteralExpr*>(expr)) {
        out_type = std::make_shared<Type>(TypeKind::Bool);
        literal->resolved_type = out_type;
        return true;
    }
    if (auto bin = dynamic_cast<BinaryExpr*>(expr)) {
        std::shared_ptr<Type> left_type;
        std::shared_ptr<Type> right_type;
        if (!analyze_expression(bin->left.get(), left_type)) {
            return false;
        }
        if (!analyze_expression(bin->right.get(), right_type)) {
            return false;
        }
        if (bin->op == "+" || bin->op == "-" || bin->op == "*" || bin->op == "/" || bin->op == "%") {
            if (left_type->is_integer() && right_type->is_integer()) {
                out_type = left_type;
                bin->resolved_type = out_type;
                return true;
            }
            errors_.push_back("Invalid arithmetic operands");
            return false;
        }
        if (bin->op == "==" || bin->op == "!=" || bin->op == "<" || bin->op == "<=" || bin->op == ">" || bin->op == ">=") {
            if (left_type->is_integer() && right_type->is_integer()) {
                out_type = std::make_shared<Type>(TypeKind::Bool);
                bin->resolved_type = out_type;
                return true;
            }
            errors_.push_back("Invalid comparison operands");
            return false;
        }
        if (bin->op == "&&" || bin->op == "||") {
            if (left_type->kind == TypeKind::Bool && right_type->kind == TypeKind::Bool) {
                out_type = std::make_shared<Type>(TypeKind::Bool);
                bin->resolved_type = out_type;
                return true;
            }
            errors_.push_back("Logical operators require bool operands");
            return false;
        }
        if (bin->op == "=") {
            if (!check_assignment(left_type, right_type)) {
                errors_.push_back("Invalid assignment target or incompatible type");
                return false;
            }
            out_type = left_type;
            bin->resolved_type = out_type;
            return true;
        }
        errors_.push_back("Unsupported binary operator: " + bin->op);
        return false;
    }
    if (auto unary = dynamic_cast<UnaryExpr*>(expr)) {
        std::shared_ptr<Type> operand_type;
        if (!analyze_expression(unary->operand.get(), operand_type)) {
            return false;
        }
        if (unary->op == "!" && operand_type->kind == TypeKind::Bool) {
            out_type = std::make_shared<Type>(TypeKind::Bool);
            unary->resolved_type = out_type;
            return true;
        }
        if ((unary->op == "+" || unary->op == "-") && operand_type->is_integer()) {
            out_type = operand_type;
            unary->resolved_type = out_type;
            return true;
        }
        errors_.push_back("Unsupported unary operator: " + unary->op);
        return false;
    }
    if (auto call = dynamic_cast<CallExpr*>(expr)) {
        std::shared_ptr<Type> callee_type;
        if (!analyze_expression(call->callee.get(), callee_type)) {
            return false;
        }
        auto fn_type = std::dynamic_pointer_cast<FunctionType>(callee_type);
        if (!fn_type) {
            errors_.push_back("Call target is not a function");
            return false;
        }
        if (call->arguments.size() != fn_type->params.size()) {
            errors_.push_back("Function call argument count mismatch");
            return false;
        }
        for (size_t i = 0; i < call->arguments.size(); ++i) {
            std::shared_ptr<Type> arg_type;
            if (!analyze_expression(call->arguments[i].get(), arg_type)) {
                return false;
            }
            if (!check_assignment(fn_type->params[i], arg_type)) {
                errors_.push_back("Function call argument type mismatch");
                return false;
            }
        }
        out_type = fn_type->return_type;
        call->resolved_type = out_type;
        return true;
    }

    errors_.push_back("Unsupported expression type");
    return false;
}

bool SemanticAnalyzer::check_assignment(const std::shared_ptr<Type>& target, const std::shared_ptr<Type>& source) {
    if (types_equal(target, source)) {
        return true;
    }
    if (source->kind == TypeKind::UntypedInteger && target->is_integer()) {
        return true;
    }
    return false;
}

bool SemanticAnalyzer::types_equal(const std::shared_ptr<Type>& a, const std::shared_ptr<Type>& b) {
    if (a->kind != b->kind) {
        return false;
    }
    if (a->kind == TypeKind::Pointer) {
        auto pa = std::static_pointer_cast<PointerType>(a);
        auto pb = std::static_pointer_cast<PointerType>(b);
        return types_equal(pa->target, pb->target);
    }
    if (a->kind == TypeKind::Function) {
        auto fa = std::static_pointer_cast<FunctionType>(a);
        auto fb = std::static_pointer_cast<FunctionType>(b);
        if (!types_equal(fa->return_type, fb->return_type)) {
            return false;
        }
        if (fa->params.size() != fb->params.size()) {
            return false;
        }
        for (size_t i = 0; i < fa->params.size(); ++i) {
            if (!types_equal(fa->params[i], fb->params[i])) {
                return false;
            }
        }
        return true;
    }
    return true;
}

}

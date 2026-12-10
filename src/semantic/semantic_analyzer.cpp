
#include "semantic/semantic_analyzer.hpp"

#include <utility>

void SemanticAnalyzer::analyze(const Program& program) {
    scopes.clear();
    errors.clear();
    functionReturnTypes.clear();

    beginScope();

    // Register all functions first to support forward references.
    for (const auto& statement : program.statements) {
        const auto* function =
            dynamic_cast<const FunctionDecl*>(statement.get());

        if (!function) {
            continue;
        }

        Symbol symbol;
        symbol.kind = SymbolKind::Function;
        symbol.type = "function";
        symbol.returnType = function->returnType.empty()
            ? "any"
            : function->returnType;

        for (const auto& parameter : function->parameters) {
            symbol.parameterTypes.push_back(
                parameter.typeAnnotation.empty()
                    ? "any"
                    : parameter.typeAnnotation
            );
        }

        declare(function->name, std::move(symbol));
    }

    for (const auto& statement : program.statements) {
        analyzeStatement(*statement);
    }

    endScope();
}

const std::vector<SemanticError>& SemanticAnalyzer::getErrors() const {
    return errors;
}

void SemanticAnalyzer::beginScope() {
    scopes.emplace_back();
}

void SemanticAnalyzer::endScope() {
    if (!scopes.empty()) {
        scopes.pop_back();
    }
}

bool SemanticAnalyzer::declare(
    const Token& name,
    Symbol symbol
) {
    if (scopes.empty()) {
        return false;
    }

    auto& currentScope = scopes.back();

    if (currentScope.contains(name.lexeme)) {
        reportError(
            "Duplicate declaration of '" + name.lexeme + "'",
            name.location
        );

        return false;
    }

    currentScope.emplace(name.lexeme, std::move(symbol));
    return true;
}

SemanticAnalyzer::Symbol* SemanticAnalyzer::resolve(
    const std::string& name
) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->find(name);

        if (found != it->end()) {
            return &found->second;
        }
    }

    return nullptr;
}

void SemanticAnalyzer::reportError(
    const std::string& message,
    const SourceLocation& location
) {
    errors.push_back({message, location});
}

bool SemanticAnalyzer::isCompatible(
    const std::string& expected,
    const std::string& actual
) {
    return expected == "any" ||
           actual == "any" ||
           expected == actual;
}

void SemanticAnalyzer::checkType(
    const std::string& expected,
    const std::string& actual,
    const SourceLocation& location,
    const std::string& context
) {
    if (!isCompatible(expected, actual)) {
        reportError(
            context + ": expected '" + expected +
            "', got '" + actual + "'",
            location
        );
    }
}

void SemanticAnalyzer::analyzeBlockContents(const BlockStmt& block) {
    for (const auto& statement : block.statements) {
        analyzeStatement(*statement);
    }
}

void SemanticAnalyzer::analyzeFunction(const FunctionDecl& function) {
    beginScope();

    for (const auto& parameter : function.parameters) {
        Symbol symbol;
        symbol.kind = SymbolKind::Variable;
        symbol.type = parameter.typeAnnotation.empty()
            ? "any"
            : parameter.typeAnnotation;

        declare(parameter.name, std::move(symbol));
    }

    functionReturnTypes.push_back(
        function.returnType.empty() ? "any" : function.returnType
    );

    if (function.body) {
        // Function body shares scope with its parameters.
        analyzeBlockContents(*function.body);
    }

    functionReturnTypes.pop_back();

    endScope();
}

void SemanticAnalyzer::analyzeStatement(const Stmt& statement) {
    if (const auto* node = dynamic_cast<const VariableDecl*>(&statement)) {
        std::string actualType = "any";

        if (node->initializer) {
            actualType = analyzeExpression(*node->initializer);
        }

        const std::string declaredType = node->typeAnnotation.empty()
            ? actualType
            : node->typeAnnotation;

        if (node->initializer && !node->typeAnnotation.empty()) {
            checkType(
                declaredType,
                actualType,
                node->name.location,
                "Variable initialization"
            );
        }

        Symbol symbol;
        symbol.kind = SymbolKind::Variable;
        symbol.type = declaredType;
        symbol.isConst = node->keyword.type == TokenType::Const;

        declare(node->name, std::move(symbol));
        return;
    }

    if (const auto* node = dynamic_cast<const FunctionDecl*>(&statement)) {
        analyzeFunction(*node);
        return;
    }

    if (const auto* node = dynamic_cast<const BlockStmt*>(&statement)) {
        beginScope();
        analyzeBlockContents(*node);
        endScope();
        return;
    }

    if (const auto* node = dynamic_cast<const ExpressionStmt*>(&statement)) {
        analyzeExpression(*node->expression);
        return;
    }

    if (const auto* node = dynamic_cast<const IfStmt*>(&statement)) {
        analyzeExpression(*node->condition);

        if (node->thenBranch) {
            analyzeStatement(*node->thenBranch);
        }

        if (node->elseBranch) {
            analyzeStatement(*node->elseBranch);
        }

        return;
    }

    if (const auto* node = dynamic_cast<const WhileStmt*>(&statement)) {
        analyzeExpression(*node->condition);

        if (node->body) {
            analyzeStatement(*node->body);
        }

        return;
    }

    if (const auto* node = dynamic_cast<const ReturnStmt*>(&statement)) {
        if (functionReturnTypes.empty()) {
            reportError(
                "Return statement outside a function",
                node->keyword.location
            );
            return;
        }

        const std::string actualType = node->value
            ? analyzeExpression(*node->value)
            : "void";

        checkType(
            functionReturnTypes.back(),
            actualType,
            node->keyword.location,
            "Return type"
        );

        return;
    }
}

std::string SemanticAnalyzer::analyzeExpression(const Expr& expression) {
    if (const auto* node = dynamic_cast<const LiteralExpr*>(&expression)) {
        switch (node->value.type) {
            case TokenType::Number:
                return "number";

            case TokenType::String:
                return "string";

            case TokenType::True:
            case TokenType::False:
                return "boolean";

            default:
                return "any";
        }
    }

    if (const auto* node = dynamic_cast<const IdentifierExpr*>(&expression)) {
        Symbol* symbol = resolve(node->name.lexeme);

        if (!symbol) {
            reportError(
                "Undefined identifier '" + node->name.lexeme + "'",
                node->name.location
            );

            return "any";
        }

        return symbol->type;
    }

    if (const auto* node = dynamic_cast<const UnaryExpr*>(&expression)) {
        const std::string operandType = analyzeExpression(*node->right);
        const std::string& op = node->op.lexeme;

        if (op == "!") {
            checkType("boolean", operandType, node->op.location, "Logical NOT");
            return "boolean";
        }

        if (op == "-" || op == "+" || op == "++" || op == "--") {
            checkType("number", operandType, node->op.location, "Unary operator");
            return "number";
        }

        return "any";
    }

    if (const auto* node = dynamic_cast<const BinaryExpr*>(&expression)) {
        const std::string leftType = analyzeExpression(*node->left);
        const std::string rightType = analyzeExpression(*node->right);
        const std::string& op = node->op.lexeme;

        if (op == "+") {
            if (leftType == "any" || rightType == "any") {
                return "any";
            }

            if (leftType == "number" && rightType == "number") {
                return "number";
            }

            if (leftType == "string" && rightType == "string") {
                return "string";
            }

            reportError(
                "Operator '+' requires two numbers or two strings",
                node->op.location
            );

            return "any";
        }

        if (op == "-" || op == "*" || op == "/" || op == "%") {
            checkType("number", leftType, node->op.location, "Left operand");
            checkType("number", rightType, node->op.location, "Right operand");
            return "number";
        }

        if (op == "<" || op == ">" || op == "<=" || op == ">=") {
            checkType("number", leftType, node->op.location, "Left operand");
            checkType("number", rightType, node->op.location, "Right operand");
            return "boolean";
        }

        if (op == "==" || op == "===" || op == "!=" || op == "!==") {
            if (!isCompatible(leftType, rightType)) {
                reportError(
                    "Cannot compare '" + leftType +
                    "' with '" + rightType + "'",
                    node->op.location
                );
            }

            return "boolean";
        }

        if (op == "&&" || op == "||") {
            checkType("boolean", leftType, node->op.location, "Left operand");
            checkType("boolean", rightType, node->op.location, "Right operand");
            return "boolean";
        }

        return "any";
    }

    if (const auto* node = dynamic_cast<const AssignmentExpr*>(&expression)) {
        const auto* identifier =
            dynamic_cast<const IdentifierExpr*>(node->target.get());

        if (!identifier) {
            reportError(
                "Invalid assignment target",
                node->op.location
            );

            analyzeExpression(*node->value);
            return "any";
        }

        Symbol* symbol = resolve(identifier->name.lexeme);

        if (!symbol) {
            reportError(
                "Undefined identifier '" + identifier->name.lexeme + "'",
                identifier->name.location
            );

            analyzeExpression(*node->value);
            return "any";
        }

        if (symbol->kind == SymbolKind::Function) {
            reportError(
                "Cannot assign to function '" + identifier->name.lexeme + "'",
                identifier->name.location
            );
        }

        if (symbol->isConst) {
            reportError(
                "Cannot assign to constant '" + identifier->name.lexeme + "'",
                identifier->name.location
            );
        }

        const std::string valueType = analyzeExpression(*node->value);

        checkType(
            symbol->type,
            valueType,
            node->op.location,
            "Assignment"
        );

        if (node->op.lexeme != "=") {
            checkType(
                "number",
                symbol->type,
                node->op.location,
                "Compound assignment target"
            );

            checkType(
                "number",
                valueType,
                node->op.location,
                "Compound assignment value"
            );
        }

        return symbol->type;
    }

    if (const auto* node = dynamic_cast<const CallExpr*>(&expression)) {
        const auto* identifier =
            dynamic_cast<const IdentifierExpr*>(node->callee.get());

        if (!identifier) {
            analyzeExpression(*node->callee);

            for (const auto& argument : node->arguments) {
                analyzeExpression(*argument);
            }

            reportError(
                "Only named functions are supported as call targets",
                node->callee ? SourceLocation{} : SourceLocation{}
            );

            return "any";
        }

        Symbol* found = resolve(identifier->name.lexeme);

        if (!found) {
            reportError(
                "Undefined identifier '" + identifier->name.lexeme + "'",
                identifier->name.location
            );

            for (const auto& argument : node->arguments) {
                analyzeExpression(*argument);
            }

            return "any";
        }

        // Copy the signature before analyzing arguments.
        const Symbol function = *found;

        if (function.kind != SymbolKind::Function) {
            reportError(
                "'" + identifier->name.lexeme + "' is not a function",
                identifier->name.location
            );

            for (const auto& argument : node->arguments) {
                analyzeExpression(*argument);
            }

            return "any";
        }

        if (node->arguments.size() != function.parameterTypes.size()) {
            reportError(
                "Function '" + identifier->name.lexeme +
                "' expects " + std::to_string(function.parameterTypes.size()) +
                " arguments, got " + std::to_string(node->arguments.size()),
                identifier->name.location
            );
        }

        for (std::size_t i = 0; i < node->arguments.size(); ++i) {
            const std::string argumentType =
                analyzeExpression(*node->arguments[i]);

            if (i < function.parameterTypes.size()) {
                checkType(
                    function.parameterTypes[i],
                    argumentType,
                    identifier->name.location,
                    "Argument " + std::to_string(i + 1)
                );
            }
        }

        return function.returnType;
    }

    return "any";
}


#pragma once

#include "parser/ast.hpp"

#include <string>
#include <unordered_map>
#include <vector>

struct SemanticError {
    std::string message;
    SourceLocation location;
};

class SemanticAnalyzer {
public:
    void analyze(const Program& program);

    const std::vector<SemanticError>& getErrors() const;

private:
    enum class SymbolKind {
        Variable,
        Function
    };

    struct Symbol {
        SymbolKind kind = SymbolKind::Variable;
        std::string type = "any";
        std::vector<std::string> parameterTypes;
        std::string returnType = "any";
        bool isConst = false;
    };

    using Scope = std::unordered_map<std::string, Symbol>;

    std::vector<Scope> scopes;
    std::vector<SemanticError> errors;
    std::vector<std::string> functionReturnTypes;

    void beginScope();
    void endScope();

    bool declare(
        const Token& name,
        Symbol symbol
    );

    Symbol* resolve(const std::string& name);

    void reportError(
        const std::string& message,
        const SourceLocation& location
    );

    void analyzeStatement(const Stmt& statement);
    std::string analyzeExpression(const Expr& expression);

    void analyzeBlockContents(const BlockStmt& block);
    void analyzeFunction(const FunctionDecl& function);

    void checkType(
        const std::string& expected,
        const std::string& actual,
        const SourceLocation& location,
        const std::string& context
    );

    static bool isCompatible(
        const std::string& expected,
        const std::string& actual
    );
};

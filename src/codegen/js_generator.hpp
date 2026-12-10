#pragma once

#include "parser/ast.hpp"

#include <sstream>
#include <string>

class JSGenerator {
public:
    std::string generate(const Program& program);

private:
    std::ostringstream output;
    unsigned int indentLevel = 0;

    void writeIndent();
    void writeStatement(const Stmt& statement);
    void writeBlockContents(const BlockStmt& block);
    std::string generateExpression(const Expr& expression);
};

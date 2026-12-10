
#pragma once

#include "ir/ir.hpp"
#include "parser/ast.hpp"

#include <string>

class IRGenerator {
public:
    IRProgram generate(const Program& program);

private:
    IRProgram irProgram;
    IRFunction* currentFunction = nullptr;

    unsigned int temporaryCounter = 0;
    unsigned int labelCounter = 0;

    IROperand createTemporary();
    std::string createLabel();

    void emit(
        IROp op,
        IROperand destination = {},
        IROperand operand1 = {},
        IROperand operand2 = {},
        std::string metadata = {}
    );

    void emitLabel(const std::string& label);

    void generateFunction(const FunctionDecl& function);
    void generateStatement(const Stmt& statement);
    IROperand generateExpression(const Expr& expression);

    IROp binaryOperator(const std::string& op) const;
    IROp unaryOperator(const std::string& op) const;
};

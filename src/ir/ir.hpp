
#pragma once

#include <string>
#include <utility>
#include <vector>

enum class IROp {
    // Data movement
    Move,

    // Arithmetic
    Add,
    Subtract,
    Multiply,
    Divide,
    Modulo,

    // Comparison
    Equal,
    NotEqual,
    StrictEqual,
    StrictNotEqual,
    Less,
    Greater,
    LessEqual,
    GreaterEqual,

    // Logical
    LogicalAnd,
    LogicalOr,
    LogicalNot,
    Negate,

    // Control flow
    Label,
    Jump,
    JumpIfTrue,
    JumpIfFalse,

    // Functions
    FunctionBegin,
    FunctionEnd,
    Parameter,
    Argument,
    Call,
    Return
};

struct IROperand {
    enum class Kind {
        None,
        Variable,
        Temporary,
        Constant,
        Label
    };

    Kind kind = Kind::None;
    std::string value;

    static IROperand none() {
        return {};
    }

    static IROperand variable(std::string name) {
        return {Kind::Variable, std::move(name)};
    }

    static IROperand temporary(std::string name) {
        return {Kind::Temporary, std::move(name)};
    }

    static IROperand constant(std::string value) {
        return {Kind::Constant, std::move(value)};
    }

    static IROperand label(std::string name) {
        return {Kind::Label, std::move(name)};
    }
};

struct IRInstruction {
    IROp op = IROp::Move;

    IROperand destination;
    IROperand operand1;
    IROperand operand2;

    std::string metadata;
};

struct IRFunction {
    std::string name;
    std::vector<std::string> parameters;
    std::vector<IRInstruction> instructions;
};

struct IRProgram {
    std::vector<IRFunction> functions;
};

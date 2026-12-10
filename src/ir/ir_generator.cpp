
#include "ir/ir_generator.hpp"

#include <utility>
#include <vector>

IRProgram IRGenerator::generate(const Program& program) {
    irProgram = {};
    temporaryCounter = 0;
    labelCounter = 0;
    currentFunction = nullptr;

    // Generate top-level executable statements inside main.
    IRFunction mainFunction;
    mainFunction.name = "main";

    irProgram.functions.push_back(std::move(mainFunction));
    currentFunction = &irProgram.functions.back();

    for (const auto& statement : program.statements) {
        if (dynamic_cast<const FunctionDecl*>(statement.get())) {
            continue;
        }

        generateStatement(*statement);
    }

    currentFunction = nullptr;

    // Generate declared functions.
    for (const auto& statement : program.statements) {
        if (const auto* function =
                dynamic_cast<const FunctionDecl*>(statement.get())) {
            generateFunction(*function);
        }
    }

    return std::move(irProgram);
}

IROperand IRGenerator::createTemporary() {
    return IROperand::temporary(
        "t" + std::to_string(temporaryCounter++)
    );
}

std::string IRGenerator::createLabel() {
    return "L" + std::to_string(labelCounter++);
}

void IRGenerator::emit(
    IROp op,
    IROperand destination,
    IROperand operand1,
    IROperand operand2,
    std::string metadata
) {
    if (!currentFunction) {
        return;
    }

    currentFunction->instructions.push_back({
        op,
        std::move(destination),
        std::move(operand1),
        std::move(operand2),
        std::move(metadata)
    });
}

void IRGenerator::emitLabel(const std::string& label) {
    emit(
        IROp::Label,
        {},
        {},
        {},
        label
    );
}

IROp IRGenerator::binaryOperator(const std::string& op) const {
    if (op == "+") return IROp::Add;
    if (op == "-") return IROp::Subtract;
    if (op == "*") return IROp::Multiply;
    if (op == "/") return IROp::Divide;
    if (op == "%") return IROp::Modulo;

    if (op == "==") return IROp::Equal;
    if (op == "!=") return IROp::NotEqual;
    if (op == "===") return IROp::StrictEqual;
    if (op == "!==") return IROp::StrictNotEqual;

    if (op == "<") return IROp::Less;
    if (op == ">") return IROp::Greater;
    if (op == "<=") return IROp::LessEqual;
    if (op == ">=") return IROp::GreaterEqual;

    if (op == "&&") return IROp::LogicalAnd;
    if (op == "||") return IROp::LogicalOr;

    return IROp::Move;
}

IROp IRGenerator::unaryOperator(const std::string& op) const {
    if (op == "!") return IROp::LogicalNot;
    if (op == "-") return IROp::Negate;

    return IROp::Move;
}

void IRGenerator::generateFunction(const FunctionDecl& function) {
    IRFunction irFunction;
    irFunction.name = function.name.lexeme;

    for (const auto& parameter : function.parameters) {
        irFunction.parameters.push_back(parameter.name.lexeme);
    }

    irProgram.functions.push_back(std::move(irFunction));

    currentFunction = &irProgram.functions.back();

    if (function.body) {
        for (const auto& statement : function.body->statements) {
            generateStatement(*statement);
        }
    }

    currentFunction = nullptr;
}

void IRGenerator::generateStatement(const Stmt& statement) {
    if (const auto* node = dynamic_cast<const VariableDecl*>(&statement)) {
        if (node->initializer) {
            IROperand value = generateExpression(*node->initializer);

            emit(
                IROp::Move,
                IROperand::variable(node->name.lexeme),
                std::move(value)
            );
        }

        return;
    }

    if (const auto* node = dynamic_cast<const ExpressionStmt*>(&statement)) {
        generateExpression(*node->expression);
        return;
    }

    if (const auto* node = dynamic_cast<const BlockStmt*>(&statement)) {
        for (const auto& child : node->statements) {
            generateStatement(*child);
        }

        return;
    }

    if (const auto* node = dynamic_cast<const ReturnStmt*>(&statement)) {
        IROperand value;

        if (node->value) {
            value = generateExpression(*node->value);
        }

        emit(
            IROp::Return,
            {},
            std::move(value)
        );

        return;
    }

    if (const auto* node = dynamic_cast<const IfStmt*>(&statement)) {
        IROperand condition = generateExpression(*node->condition);

        const std::string elseLabel = createLabel();
        const std::string endLabel = createLabel();

        emit(
            IROp::JumpIfFalse,
            IROperand::label(
                node->elseBranch ? elseLabel : endLabel
            ),
            std::move(condition)
        );

        if (node->thenBranch) {
            generateStatement(*node->thenBranch);
        }

        if (node->elseBranch) {
            emit(IROp::Jump, IROperand::label(endLabel));

            emitLabel(elseLabel);
            generateStatement(*node->elseBranch);
        }

        emitLabel(endLabel);
        return;
    }

    if (const auto* node = dynamic_cast<const WhileStmt*>(&statement)) {
        const std::string startLabel = createLabel();
        const std::string endLabel = createLabel();

        emitLabel(startLabel);

        IROperand condition = generateExpression(*node->condition);

        emit(
            IROp::JumpIfFalse,
            IROperand::label(endLabel),
            std::move(condition)
        );

        if (node->body) {
            generateStatement(*node->body);
        }

        emit(IROp::Jump, IROperand::label(startLabel));

        emitLabel(endLabel);
        return;
    }
}

IROperand IRGenerator::generateExpression(const Expr& expression) {
    if (const auto* node = dynamic_cast<const LiteralExpr*>(&expression)) {
        return IROperand::constant(node->value.lexeme);
    }

    if (const auto* node = dynamic_cast<const IdentifierExpr*>(&expression)) {
        return IROperand::variable(node->name.lexeme);
    }

    if (const auto* node = dynamic_cast<const UnaryExpr*>(&expression)) {
        IROperand operand = generateExpression(*node->right);

        const std::string& op = node->op.lexeme;

        // Initial implementation: prefix/postfix increment and decrement.
        // Both forms update the variable and return its resulting value.
        if (op == "++" || op == "--") {
            const auto* identifier =
                dynamic_cast<const IdentifierExpr*>(node->right.get());

            if (identifier) {
                IROperand variable =
                    IROperand::variable(identifier->name.lexeme);

                IROperand one = IROperand::constant("1");

                emit(
                    op == "++" ? IROp::Add : IROp::Subtract,
                    variable,
                    variable,
                    one
                );

                return variable;
            }
        }

        IROperand result = createTemporary();

        emit(
            unaryOperator(op),
            result,
            std::move(operand)
        );

        return result;
    }

    if (const auto* node = dynamic_cast<const BinaryExpr*>(&expression)) {
        // Evaluate left and right expressions before emitting the operation.
        IROperand left = generateExpression(*node->left);
        IROperand right = generateExpression(*node->right);

        IROperand result = createTemporary();

        emit(
            binaryOperator(node->op.lexeme),
            result,
            std::move(left),
            std::move(right)
        );

        return result;
    }

    if (const auto* node = dynamic_cast<const AssignmentExpr*>(&expression)) {
        const auto* identifier =
            dynamic_cast<const IdentifierExpr*>(node->target.get());

        if (!identifier) {
            return {};
        }

        IROperand target =
            IROperand::variable(identifier->name.lexeme);

        IROperand value = generateExpression(*node->value);

        if (node->op.lexeme == "=") {
            emit(
                IROp::Move,
                target,
                value
            );
        } else {
            IROp op = IROp::Add;

            if (node->op.lexeme == "-=") op = IROp::Subtract;
            if (node->op.lexeme == "*=") op = IROp::Multiply;
            if (node->op.lexeme == "/=") op = IROp::Divide;

            emit(
                op,
                target,
                target,
                value
            );
        }

        return target;
    }

    if (const auto* node = dynamic_cast<const CallExpr*>(&expression)) {
        std::vector<IROperand> arguments;

        for (const auto& argument : node->arguments) {
            arguments.push_back(generateExpression(*argument));
        }

        for (const auto& argument : arguments) {
            emit(
                IROp::Argument,
                {},
                argument
            );
        }

        const auto* identifier =
            dynamic_cast<const IdentifierExpr*>(node->callee.get());

        const std::string functionName = identifier
            ? identifier->name.lexeme
            : "<indirect>";

        IROperand result = createTemporary();

        emit(
            IROp::Call,
            result,
            {},
            {},
            functionName
        );

        return result;
    }

    return {};
}

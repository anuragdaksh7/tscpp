
#include "ir/ir_printer.hpp"

#include <ostream>

std::string IRPrinter::formatOperand(const IROperand& operand) const {
    switch (operand.kind) {
        case IROperand::Kind::None:
            return "";

        case IROperand::Kind::Variable:
        case IROperand::Kind::Temporary:
        case IROperand::Kind::Label:
            return operand.value;

        case IROperand::Kind::Constant:
            return operand.value;
    }

    return "<unknown>";
}

void IRPrinter::printInstruction(
    const IRInstruction& instruction,
    std::ostream& out
) const {
    const std::string destination = formatOperand(instruction.destination);
    const std::string left = formatOperand(instruction.operand1);
    const std::string right = formatOperand(instruction.operand2);

    switch (instruction.op) {
        // Data movement
        case IROp::Move:
            out << destination << " = " << left;
            break;

        // Arithmetic
        case IROp::Add:
            out << destination << " = " << left << " + " << right;
            break;

        case IROp::Subtract:
            out << destination << " = " << left << " - " << right;
            break;

        case IROp::Multiply:
            out << destination << " = " << left << " * " << right;
            break;

        case IROp::Divide:
            out << destination << " = " << left << " / " << right;
            break;

        case IROp::Modulo:
            out << destination << " = " << left << " % " << right;
            break;

        // Comparison
        case IROp::Equal:
            out << destination << " = " << left << " == " << right;
            break;

        case IROp::NotEqual:
            out << destination << " = " << left << " != " << right;
            break;

        case IROp::StrictEqual:
            out << destination << " = " << left << " === " << right;
            break;

        case IROp::StrictNotEqual:
            out << destination << " = " << left << " !== " << right;
            break;

        case IROp::Less:
            out << destination << " = " << left << " < " << right;
            break;

        case IROp::Greater:
            out << destination << " = " << left << " > " << right;
            break;

        case IROp::LessEqual:
            out << destination << " = " << left << " <= " << right;
            break;

        case IROp::GreaterEqual:
            out << destination << " = " << left << " >= " << right;
            break;

        // Logical
        case IROp::LogicalAnd:
            out << destination << " = " << left << " && " << right;
            break;

        case IROp::LogicalOr:
            out << destination << " = " << left << " || " << right;
            break;

        case IROp::LogicalNot:
            out << destination << " = !" << left;
            break;

        case IROp::Negate:
            out << destination << " = -" << left;
            break;

        // Control flow
        case IROp::Label:
            out << instruction.metadata << ":";
            break;

        case IROp::Jump:
            out << "GOTO " << formatOperand(instruction.destination);
            break;

        case IROp::JumpIfTrue:
            out << "IF " << left << " GOTO "
                << formatOperand(instruction.destination);
            break;

        case IROp::JumpIfFalse:
            out << "IF_FALSE " << left << " GOTO "
                << formatOperand(instruction.destination);
            break;

        // Functions
        case IROp::FunctionBegin:
            out << "FUNCTION " << instruction.metadata;
            break;

        case IROp::FunctionEnd:
            out << "END FUNCTION";
            break;

        case IROp::Parameter:
            out << "PARAM " << left;
            break;

        case IROp::Argument:
            out << "ARG " << left;
            break;

        case IROp::Call:
            if (!destination.empty()) {
                out << destination << " = ";
            }

            out << "CALL " << instruction.metadata;
            break;

        case IROp::Return:
            out << "RETURN";

            if (!left.empty()) {
                out << " " << left;
            }

            break;
    }

    out << '\n';
}

void IRPrinter::print(
    const IRProgram& program,
    std::ostream& out
) const {
    for (const auto& function : program.functions) {
        out << "FUNCTION " << function.name << "(";

        for (std::size_t i = 0; i < function.parameters.size(); ++i) {
            if (i > 0) {
                out << ", ";
            }

            out << function.parameters[i];
        }

        out << ")\n";

        for (const auto& instruction : function.instructions) {
            out << "    ";
            printInstruction(instruction, out);
        }

        out << "END FUNCTION\n\n";
    }
}

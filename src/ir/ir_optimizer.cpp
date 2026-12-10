
#include "ir/ir_optimizer.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>

namespace {

bool parseNumber(const std::string& value, double& result) {
    try {
        std::size_t parsed = 0;
        result = std::stod(value, &parsed);

        return parsed == value.size() && std::isfinite(result);
    } catch (...) {
        return false;
    }
}

std::string formatNumber(double value) {
    if (value == 0.0) {
        return "0";
    }

    std::ostringstream out;
    out << std::setprecision(15) << value;
    return out.str();
}

bool foldInstruction(IRInstruction& instruction) {
    double left = 0.0;
    double right = 0.0;

    if (!parseNumber(instruction.operand1.value, left) ||
        !parseNumber(instruction.operand2.value, right)) {
        return false;
    }

    double result = 0.0;
    bool isComparison = false;
    bool comparisonResult = false;

    switch (instruction.op) {
        case IROp::Add:
            result = left + right;
            break;

        case IROp::Subtract:
            result = left - right;
            break;

        case IROp::Multiply:
            result = left * right;
            break;

        case IROp::Divide:
            if (right == 0.0) return false;
            result = left / right;
            break;

        case IROp::Modulo:
            if (right == 0.0) return false;
            result = std::fmod(left, right);
            break;

        case IROp::Equal:
        case IROp::StrictEqual:
            isComparison = true;
            comparisonResult = left == right;
            break;

        case IROp::NotEqual:
        case IROp::StrictNotEqual:
            isComparison = true;
            comparisonResult = left != right;
            break;

        case IROp::Less:
            isComparison = true;
            comparisonResult = left < right;
            break;

        case IROp::Greater:
            isComparison = true;
            comparisonResult = left > right;
            break;

        case IROp::LessEqual:
            isComparison = true;
            comparisonResult = left <= right;
            break;

        case IROp::GreaterEqual:
            isComparison = true;
            comparisonResult = left >= right;
            break;

        default:
            return false;
    }

    if (!isComparison && !std::isfinite(result)) {
        return false;
    }

    instruction.op = IROp::Move;
    instruction.operand1 = IROperand::constant(
        isComparison
            ? (comparisonResult ? "true" : "false")
            : formatNumber(result)
    );
    instruction.operand2 = IROperand::none();
    instruction.metadata.clear();

    return true;
}

} // namespace

void IROptimizer::optimize(IRProgram& program) const {
    for (auto& function : program.functions) {
        optimizeFunction(function);
    }
}

void IROptimizer::optimizeFunction(IRFunction& function) const {
    std::unordered_map<std::string, IROperand> constants;

    for (auto& instruction : function.instructions) {
        // A label starts a new basic block.
        if (instruction.op == IROp::Label) {
            constants.clear();
            continue;
        }

        auto propagate = [&](IROperand& operand) {
            if (operand.kind != IROperand::Kind::Temporary) {
                return;
            }

            auto it = constants.find(operand.value);

            if (it != constants.end()) {
                operand = it->second;
            }
        };

        propagate(instruction.operand1);
        propagate(instruction.operand2);

        foldInstruction(instruction);

        // Remember temporary values that are now constants.
        if (
            instruction.op == IROp::Move &&
            instruction.destination.kind == IROperand::Kind::Temporary &&
            instruction.operand1.kind == IROperand::Kind::Constant
        ) {
            constants[instruction.destination.value] = instruction.operand1;
        }

        // Do not propagate values across control-flow edges.
        if (
            instruction.op == IROp::Jump ||
            instruction.op == IROp::JumpIfTrue ||
            instruction.op == IROp::JumpIfFalse
        ) {
            constants.clear();
        }
    }
}

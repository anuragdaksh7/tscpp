
#include "ir/ir_verifier.hpp"

#include <ostream>
#include <string>
#include <unordered_set>

bool IRVerifier::verify(const IRProgram& program, std::ostream& out) const {
    bool valid = true;

    auto report = [&](const std::string& message) {
        out << "IR verification error: " << message << '\n';
        valid = false;
    };

    // Check function names across the entire program.
    std::unordered_set<std::string> functionNames;

    for (const auto& function : program.functions) {
        if (!functionNames.insert(function.name).second) {
            report("Duplicate function: " + function.name);
        }
    }

    // Verify each function independently.
    for (const auto& function : program.functions) {
        std::unordered_set<std::string> labels;
        std::unordered_set<std::string> definedTemporaries;

        // First pass: collect labels.
        for (const auto& instruction : function.instructions) {
            if (instruction.op != IROp::Label) {
                continue;
            }

            const std::string& label = instruction.metadata;

            if (label.empty()) {
                report("Empty label in function '" + function.name + "'");
                continue;
            }

            if (!labels.insert(label).second) {
                report(
                    "Duplicate label '" + label +
                    "' in function '" + function.name + "'"
                );
            }
        }

        // Second pass: validate instructions.
        for (std::size_t i = 0; i < function.instructions.size(); ++i) {
            const auto& instruction = function.instructions[i];

            const std::string location =
                " in function '" + function.name +
                "' at instruction " + std::to_string(i);

            // Check temporary operands are already defined.
            auto checkTemporaryUse = [&](const IROperand& operand) {
                if (operand.kind != IROperand::Kind::Temporary) {
                    return;
                }

                if (!definedTemporaries.contains(operand.value)) {
                    report(
                        "Temporary '" + operand.value +
                        "' used before definition" + location
                    );
                }
            };

            checkTemporaryUse(instruction.operand1);
            checkTemporaryUse(instruction.operand2);

            // Validate jump targets.
            if (
                instruction.op == IROp::Jump ||
                instruction.op == IROp::JumpIfTrue ||
                instruction.op == IROp::JumpIfFalse
            ) {
                if (instruction.destination.kind != IROperand::Kind::Label) {
                    report("Jump target is not a label" + location);
                } else if (!labels.contains(instruction.destination.value)) {
                    report(
                        "Jump references undefined label '" +
                        instruction.destination.value + "'" + location
                    );
                }
            }

            // Check temporary definitions.
            if (instruction.destination.kind == IROperand::Kind::Temporary) {
                const std::string& name = instruction.destination.value;

                if (!definedTemporaries.insert(name).second) {
                    report(
                        "Temporary '" + name +
                        "' is defined more than once" + location
                    );
                }
            }
        }
    }

    if (valid) {
        out << "IR verification successful.\n";
    }

    return valid;
}

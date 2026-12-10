#pragma once

#include "ir/ir.hpp"

#include <iosfwd>
#include <string>

class IRPrinter {
public:
    void print(const IRProgram& program, std::ostream& out) const;

private:
    std::string formatOperand(const IROperand& operand) const;

    void printInstruction(
        const IRInstruction& instruction,
        std::ostream& out
    ) const;
};

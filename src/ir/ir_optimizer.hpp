#pragma once

#include "ir/ir.hpp"

class IROptimizer {
public:
    void optimize(IRProgram& program) const;

private:
    void optimizeFunction(IRFunction& function) const;
};

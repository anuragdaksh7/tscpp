#pragma once

#include "ir/ir.hpp"

#include <iosfwd>

class IRVerifier {
public:
    bool verify(const IRProgram& program, std::ostream& out) const;
};

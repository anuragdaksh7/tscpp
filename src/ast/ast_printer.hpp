#pragma once

#include "parser/ast.hpp"

#include <iosfwd>
#include <string>

class ASTPrinter {
  public:
    void print(const Program& program, std::ostream& os) const;

  private:
    void printStatement(
      const Stmt& stmt,
      const std::string& prefix,
      bool isLast,
      std::ostream& os
    ) const;

    void printExpression(
      const Expr& expr,
      const std::string& prefix,
      bool isLast,
      std::ostream& os
    ) const;

    void printNode(
      const std::string& label,
      const std::string& prefix,
      bool isLast,
      std::ostream& os
    ) const;

    static std::string childPrefix(
      const std::string& prefix,
      bool isLast
    );
};

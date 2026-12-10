
#include "codegen/js_generator.hpp"

#include <stdexcept>

std::string JSGenerator::generate(const Program& program) {
    output.str("");
    output.clear();
    indentLevel = 0;

    for (const auto& statement : program.statements) {
        writeStatement(*statement);
        output << '\n';
    }

    return output.str();
}

void JSGenerator::writeIndent() {
    for (unsigned int i = 0; i < indentLevel; ++i) {
        output << "    ";
    }
}

void JSGenerator::writeBlockContents(const BlockStmt& block) {
    ++indentLevel;

    for (const auto& statement : block.statements) {
        writeStatement(*statement);
    }

    --indentLevel;
}

void JSGenerator::writeStatement(const Stmt& statement) {
    if (const auto* node = dynamic_cast<const VariableDecl*>(&statement)) {
        writeIndent();

        output << node->keyword.lexeme << ' '
               << node->name.lexeme;

        if (node->initializer) {
            output << " = "
                   << generateExpression(*node->initializer);
        }

        output << ";\n";
        return;
    }

    if (const auto* node = dynamic_cast<const ExpressionStmt*>(&statement)) {
        writeIndent();
        output << generateExpression(*node->expression) << ";\n";
        return;
    }

    if (const auto* node = dynamic_cast<const ReturnStmt*>(&statement)) {
        writeIndent();
        output << "return";

        if (node->value) {
            output << ' ' << generateExpression(*node->value);
        }

        output << ";\n";
        return;
    }

    if (const auto* node = dynamic_cast<const BlockStmt*>(&statement)) {
        writeIndent();
        output << "{\n";

        writeBlockContents(*node);

        writeIndent();
        output << "}\n";
        return;
    }

    if (const auto* node = dynamic_cast<const IfStmt*>(&statement)) {
        writeIndent();
        output << "if ("
               << generateExpression(*node->condition)
               << ") {\n";

        if (const auto* block =
                dynamic_cast<const BlockStmt*>(node->thenBranch.get())) {
            writeBlockContents(*block);
        } else {
            ++indentLevel;
            writeStatement(*node->thenBranch);
            --indentLevel;
        }

        writeIndent();
        output << "}";

        if (node->elseBranch) {
            output << " else {\n";

            if (const auto* block =
                    dynamic_cast<const BlockStmt*>(node->elseBranch.get())) {
                writeBlockContents(*block);
            } else {
                ++indentLevel;
                writeStatement(*node->elseBranch);
                --indentLevel;
            }

            writeIndent();
            output << "}";
        }

        output << '\n';
        return;
    }

    if (const auto* node = dynamic_cast<const WhileStmt*>(&statement)) {
        writeIndent();
        output << "while ("
               << generateExpression(*node->condition)
               << ") {\n";

        if (const auto* block =
                dynamic_cast<const BlockStmt*>(node->body.get())) {
            writeBlockContents(*block);
        } else {
            ++indentLevel;
            writeStatement(*node->body);
            --indentLevel;
        }

        writeIndent();
        output << "}\n";
        return;
    }

    if (const auto* node = dynamic_cast<const FunctionDecl*>(&statement)) {
        writeIndent();
        output << "function " << node->name.lexeme << '(';

        for (std::size_t i = 0; i < node->parameters.size(); ++i) {
            if (i > 0) {
                output << ", ";
            }

            output << node->parameters[i].name.lexeme;
        }

        output << ") {\n";

        if (node->body) {
            writeBlockContents(*node->body);
        }

        writeIndent();
        output << "}\n";
        return;
    }

    throw std::runtime_error("Unsupported statement in JS generator");
}

std::string JSGenerator::generateExpression(const Expr& expression) {
    if (const auto* node = dynamic_cast<const LiteralExpr*>(&expression)) {
        return node->value.lexeme;
    }

    if (const auto* node = dynamic_cast<const IdentifierExpr*>(&expression)) {
        return node->name.lexeme;
    }

    if (const auto* node = dynamic_cast<const UnaryExpr*>(&expression)) {
        return node->op.lexeme + generateExpression(*node->right);
    }

    if (const auto* node = dynamic_cast<const BinaryExpr*>(&expression)) {
        return "(" +
               generateExpression(*node->left) + " " +
               node->op.lexeme + " " +
               generateExpression(*node->right) + ")";
    }

    if (const auto* node = dynamic_cast<const AssignmentExpr*>(&expression)) {
        return "(" +
               generateExpression(*node->target) + " " +
               node->op.lexeme + " " +
               generateExpression(*node->value) + ")";
    }

    if (const auto* node = dynamic_cast<const CallExpr*>(&expression)) {
        std::string result =
            generateExpression(*node->callee) + "(";

        for (std::size_t i = 0; i < node->arguments.size(); ++i) {
            if (i > 0) {
                result += ", ";
            }

            result += generateExpression(*node->arguments[i]);
        }

        result += ")";
        return result;
    }

    throw std::runtime_error("Unsupported expression in JS generator");
}

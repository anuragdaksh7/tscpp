
#include "ast/ast_printer.hpp"

#include <iostream>

void ASTPrinter::printNode(
    const std::string& label,
    const std::string& prefix,
    bool isLast,
    std::ostream& out
) const {
    out << prefix
        << (isLast ? "`-- " : "|-- ")
        << label << '\n';
}

std::string ASTPrinter::childPrefix(
    const std::string& prefix,
    bool isLast
) {
    return prefix + (isLast ? "    " : "|   ");
}

void ASTPrinter::print(
    const Program& program,
    std::ostream& out
) const {
    out << "Program\n";

    for (std::size_t i = 0; i < program.statements.size(); ++i) {
        printStatement(
            *program.statements[i],
            "",
            i == program.statements.size() - 1,
            out
        );
    }
}

void ASTPrinter::printExpression(
    const Expr& expression,
    const std::string& prefix,
    bool isLast,
    std::ostream& out
) const {
    const auto nextPrefix = childPrefix(prefix, isLast);

    if (const auto* node = dynamic_cast<const LiteralExpr*>(&expression)) {
        printNode("Literal: " + node->value.lexeme, prefix, isLast, out);
        return;
    }

    if (const auto* node = dynamic_cast<const IdentifierExpr*>(&expression)) {
        printNode("Identifier: " + node->name.lexeme, prefix, isLast, out);
        return;
    }

    if (const auto* node = dynamic_cast<const UnaryExpr*>(&expression)) {
        printNode("UnaryExpr: " + node->op.lexeme, prefix, isLast, out);

        printExpression(*node->right, nextPrefix, true, out);
        return;
    }

    if (const auto* node = dynamic_cast<const BinaryExpr*>(&expression)) {
        printNode("BinaryExpr: " + node->op.lexeme, prefix, isLast, out);

        printExpression(*node->left, nextPrefix, false, out);
        printExpression(*node->right, nextPrefix, true, out);
        return;
    }

    if (const auto* node = dynamic_cast<const AssignmentExpr*>(&expression)) {
        printNode("AssignmentExpr: " + node->op.lexeme, prefix, isLast, out);

        printExpression(*node->target, nextPrefix, false, out);
        printExpression(*node->value, nextPrefix, true, out);
        return;
    }

    if (const auto* node = dynamic_cast<const CallExpr*>(&expression)) {
        printNode("CallExpr", prefix, isLast, out);

        printNode("Callee", nextPrefix, node->arguments.empty(), out);

        const auto calleePrefix = childPrefix(nextPrefix, node->arguments.empty());
        printExpression(*node->callee, calleePrefix, true, out);

        if (!node->arguments.empty()) {
            printNode("Arguments", nextPrefix, true, out);

            const auto argsPrefix = childPrefix(nextPrefix, true);

            for (std::size_t i = 0; i < node->arguments.size(); ++i) {
                printExpression(
                    *node->arguments[i],
                    argsPrefix,
                    i == node->arguments.size() - 1,
                    out
                );
            }
        }

        return;
    }

    printNode("Unknown Expression", prefix, isLast, out);
}

void ASTPrinter::printStatement(
    const Stmt& statement,
    const std::string& prefix,
    bool isLast,
    std::ostream& out
) const {
    const auto nextPrefix = childPrefix(prefix, isLast);

    if (const auto* node = dynamic_cast<const ExpressionStmt*>(&statement)) {
        printNode("ExpressionStmt", prefix, isLast, out);
        printExpression(*node->expression, nextPrefix, true, out);
        return;
    }

    if (const auto* node = dynamic_cast<const VariableDecl*>(&statement)) {
        printNode("VariableDecl", prefix, isLast, out);

        printNode("Name: " + node->name.lexeme, nextPrefix, false, out);
        printNode(
            "Type: " + (node->typeAnnotation.empty() ? "<inferred>" : node->typeAnnotation),
            nextPrefix,
            !node->initializer,
            out
        );

        if (node->initializer) {
            printNode("Initializer", nextPrefix, true, out);
            printExpression(
                *node->initializer,
                childPrefix(nextPrefix, true),
                true,
                out
            );
        }

        return;
    }

    if (const auto* node = dynamic_cast<const BlockStmt*>(&statement)) {
        printNode("BlockStmt", prefix, isLast, out);

        for (std::size_t i = 0; i < node->statements.size(); ++i) {
            printStatement(
                *node->statements[i],
                nextPrefix,
                i == node->statements.size() - 1,
                out
            );
        }

        return;
    }

    if (const auto* node = dynamic_cast<const IfStmt*>(&statement)) {
        printNode("IfStmt", prefix, isLast, out);

        printNode("Condition", nextPrefix, false, out);
        printExpression(*node->condition, childPrefix(nextPrefix, false), true, out);

        printNode("Then", nextPrefix, node->elseBranch == nullptr, out);
        printStatement(
            *node->thenBranch,
            childPrefix(nextPrefix, node->elseBranch == nullptr),
            true,
            out
        );

        if (node->elseBranch) {
            printNode("Else", nextPrefix, true, out);
            printStatement(
                *node->elseBranch,
                childPrefix(nextPrefix, true),
                true,
                out
            );
        }

        return;
    }

    if (const auto* node = dynamic_cast<const WhileStmt*>(&statement)) {
        printNode("WhileStmt", prefix, isLast, out);

        printNode("Condition", nextPrefix, false, out);
        printExpression(*node->condition, childPrefix(nextPrefix, false), true, out);

        printNode("Body", nextPrefix, true, out);
        printStatement(*node->body, childPrefix(nextPrefix, true), true, out);
        return;
    }

    if (const auto* node = dynamic_cast<const ReturnStmt*>(&statement)) {
        printNode("ReturnStmt", prefix, isLast, out);

        if (node->value) {
            printExpression(*node->value, nextPrefix, true, out);
        }

        return;
    }

    if (const auto* node = dynamic_cast<const FunctionDecl*>(&statement)) {
        printNode("FunctionDecl: " + node->name.lexeme, prefix, isLast, out);

        printNode("Parameters", nextPrefix, false, out);

        const auto paramsPrefix = childPrefix(nextPrefix, false);

        for (std::size_t i = 0; i < node->parameters.size(); ++i) {
            const auto& param = node->parameters[i];

            printNode(
                param.name.lexeme + ": " +
                    (param.typeAnnotation.empty() ? "<inferred>" : param.typeAnnotation),
                paramsPrefix,
                i == node->parameters.size() - 1,
                out
            );
        }

        printNode(
            "Return Type: " +
                (node->returnType.empty() ? "<inferred>" : node->returnType),
            nextPrefix,
            false,
            out
        );

        printNode("Body", nextPrefix, true, out);

        printStatement(
            *node->body,
            childPrefix(nextPrefix, true),
            true,
            out
        );

        return;
    }

    printNode("Unknown Statement", prefix, isLast, out);
}

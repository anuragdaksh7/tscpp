
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "ast/ast_printer.hpp"
#include "ir/ir_printer.hpp"
#include "ir/ir_generator.hpp"
#include "semantic/semantic_analyzer.hpp"
#include "ir/ir_verifier.hpp"
#include "ir/ir_optimizer.hpp"
#include "codegen/js_generator.hpp"

#include <iostream>
#include <utility>
#include <string>

int main() {
    const std::string source = R"(
        let age: number = 25;
        const name: string = "Anurag";

        function add(a: number, b: number): number {
            return a + b;
        }

        function greet(name: string): void {
            if (age >= 18) {
                return;
            } else {
                return;
            }
        }

        let result = add(10, 20);

        let x = 10;
        x = x + 5;

        while (x < 100) {
            x = x + 10;
        }
    )";

    // Step 1: Lexing
    Lexer lexer(source);

    auto tokens = lexer.tokenize();

    if (!lexer.getErrors().empty()) {
        std::cerr << "Lexer errors:\n";

        for (const auto& error : lexer.getErrors()) {
            std::cerr
                << error.location.line << ':'
                << error.location.column << " "
                << error.message << '\n';
        }

        return 1;
    }

    std::cout << "Lexing successful.\n";
    std::cout << "Tokens generated: " << tokens.size() << '\n';

    // Step 2: Parsing
    Parser parser(tokens);

    Program program = parser.parse();

    if (!parser.getErrors().empty()) {
        std::cerr << "\nParser errors:\n";

        for (const auto& error : parser.getErrors()) {
            std::cerr
                << error.location.line << ':'
                << error.location.column << " "
                << error.message << '\n';
        }

        return 1;
    }

    std::cout << "\nParsing successful.\n";
    
    // ASTPrinter printer;
    
    SemanticAnalyzer semanticAnalyzer;
    semanticAnalyzer.analyze(program);

    if (!semanticAnalyzer.getErrors().empty()) {
        std::cerr << "\nSemantic errors:\n";

        for (const auto& error : semanticAnalyzer.getErrors()) {
            std::cerr
                << "[Line " << error.location.line
                << ", Column " << error.location.column << "] "
                << error.message << '\n';
        }

        return 1;
    }

    std::cout << "Semantic analysis successful.\n";

    // IRGenerator irGenerator;
    // IRProgram irProgram = irGenerator.generate(program);

    // IROptimizer optimizer;
    // optimizer.optimize(irProgram);

    // IRVerifier irVerifier;

    // if (!irVerifier.verify(irProgram, std::cout)) {
    //     return 1;
    // }

    // std::cout << "\nGenerated IR:\n";

    // IRPrinter irPrinter;
    // irPrinter.print(irProgram, std::cout);

    JSGenerator jsGenerator;

    std::string javascript = jsGenerator.generate(program);

    std::cout << "\nGenerated JavaScript:\n";
    std::cout << javascript;

    return 0;
}

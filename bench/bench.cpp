#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "semantic/semantic_analyzer.hpp"
#include "codegen/js_generator.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

static double ms(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

static double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: tscpp_bench <file.ts> [iterations] [out.js]\n";
        return 2;
    }

    std::ifstream in(argv[1], std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    const std::string source = buffer.str();
    const int iterations = argc > 2 ? std::atoi(argv[2]) : 1;

    std::vector<double> lexT, parseT, semT, genT, totalT;
    std::string javascript;
    std::size_t tokenCount = 0;

    for (int i = 0; i < iterations; ++i) {
        auto t0 = Clock::now();

        Lexer lexer(source);
        auto tokens = lexer.tokenize();
        auto t1 = Clock::now();
        if (!lexer.getErrors().empty()) {
            std::cerr << "lexer error: " << lexer.getErrors().front().message << '\n';
            return 1;
        }

        Parser parser(tokens);
        Program program = parser.parse();
        auto t2 = Clock::now();
        if (!parser.getErrors().empty()) {
            const auto& e = parser.getErrors().front();
            std::cerr << "parser error " << e.location.line << ':' << e.location.column
                      << ' ' << e.message << '\n';
            return 1;
        }

        SemanticAnalyzer analyzer;
        analyzer.analyze(program);
        auto t3 = Clock::now();
        if (!analyzer.getErrors().empty()) {
            const auto& e = analyzer.getErrors().front();
            std::cerr << "semantic error " << e.location.line << ':' << e.location.column
                      << ' ' << e.message << '\n';
            return 1;
        }

        JSGenerator generator;
        javascript = generator.generate(program);
        auto t4 = Clock::now();

        tokenCount = tokens.size();
        lexT.push_back(ms(t0, t1));
        parseT.push_back(ms(t1, t2));
        semT.push_back(ms(t2, t3));
        genT.push_back(ms(t3, t4));
        totalT.push_back(ms(t0, t4));
    }

    if (argc > 3) {
        std::ofstream(argv[3], std::ios::binary) << javascript;
    }

    std::printf(
        "{\"bytes\":%zu,\"tokens\":%zu,\"iterations\":%d,"
        "\"lex\":%.4f,\"parse\":%.4f,\"semantic\":%.4f,\"codegen\":%.4f,\"total\":%.4f,"
        "\"first\":%.4f}\n",
        source.size(), tokenCount, iterations,
        median(lexT), median(parseT), median(semT), median(genT), median(totalT),
        totalT.front());
    return 0;
}

cmake_minimum_required(VERSION 3.20)

project(tscpp
    VERSION 0.1.0
    DESCRIPTION "A TypeScript subset compiler written in C++"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(tscpp
    src/main.cpp

    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/semantic/type_checker.cpp
    src/codegen/javascript.cpp
    src/ast/ast_printer.cpp
    src/semantic/semantic_analyzer.cpp
    src/ir/ir_printer.cpp
    src/ir/ir_generator.cpp
    src/ir/ir_verifier.cpp
    src/ir/ir_optimizer.cpp
    src/codegen/js_generator.cpp
)

target_include_directories(tscpp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(tscpp PRIVATE /W4 /permissive-)
else()
    target_compile_options(tscpp PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()


add_executable(tscpp_bench EXCLUDE_FROM_ALL
    bench/bench.cpp

    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/semantic/semantic_analyzer.cpp
    src/codegen/js_generator.cpp
)

target_include_directories(tscpp_bench PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

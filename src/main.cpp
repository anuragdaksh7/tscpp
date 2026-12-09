
#include "lexer/lexer.hpp"

#include <iomanip>
#include <iostream>
#include <string>
#include <unordered_map>

using namespace std;

std::string tokenTypeToString(TokenType type) {
    static const std::unordered_map<TokenType, std::string> names = {
        {TokenType::EndOfFile, "EOF"},
        {TokenType::Unknown, "UNKNOWN"},

        {TokenType::Let, "LET"},
        {TokenType::Const, "CONST"},
        {TokenType::Var, "VAR"},
        {TokenType::Function, "FUNCTION"},
        {TokenType::Return, "RETURN"},
        {TokenType::If, "IF"},
        {TokenType::Else, "ELSE"},
        {TokenType::While, "WHILE"},
        {TokenType::For, "FOR"},
        {TokenType::True, "TRUE"},
        {TokenType::False, "FALSE"},

        {TokenType::NumberAType, "NUMBER_TYPE"},
        {TokenType::StringType, "STRING_TYPE"},
        {TokenType::BooleanType, "BOOLEAN_TYPE"},
        {TokenType::VoidType, "VOID_TYPE"},
        {TokenType::AnyType, "ANY_TYPE"},

        {TokenType::Identifier, "IDENTIFIER"},
        {TokenType::Number, "NUMBER"},
        {TokenType::String, "STRING"},

        {TokenType::Plus, "PLUS"},
        {TokenType::Minus, "MINUS"},
        {TokenType::Star, "STAR"},
        {TokenType::Slash, "SLASH"},
        {TokenType::Percent, "PERCENT"},

        {TokenType::Equal, "EQUAL"},
        {TokenType::PlusEqual, "PLUS_EQUAL"},
        {TokenType::MinusEqual, "MINUS_EQUAL"},
        {TokenType::StarEqual, "STAR_EQUAL"},
        {TokenType::SlashEqual, "SLASH_EQUAL"},

        {TokenType::EqualEqual, "EQUAL_EQUAL"},
        {TokenType::StrictEqual, "STRICT_EQUAL"},
        {TokenType::NotEqual, "NOT_EQUAL"},
        {TokenType::StrictNotEqual, "STRICT_NOT_EQUAL"},
        {TokenType::Less, "LESS"},
        {TokenType::Greater, "GREATER"},
        {TokenType::LessEqual, "LESS_EQUAL"},
        {TokenType::GreaterEqual, "GREATER_EQUAL"},

        {TokenType::And, "AND"},
        {TokenType::Or, "OR"},
        {TokenType::Not, "NOT"},

        {TokenType::Increment, "INCREMENT"},
        {TokenType::Decrement, "DECREMENT"},

        {TokenType::Colon, "COLON"},
        {TokenType::Semicolon, "SEMICOLON"},
        {TokenType::Comma, "COMMA"},
        {TokenType::Dot, "DOT"},

        {TokenType::LeftParen, "LEFT_PAREN"},
        {TokenType::RightParen, "RIGHT_PAREN"},
        {TokenType::LeftBrace, "LEFT_BRACE"},
        {TokenType::RightBrace, "RIGHT_BRACE"},
        {TokenType::LeftBracket, "LEFT_BRACKET"},
        {TokenType::RightBracket, "RIGHT_BRACKET"},

        {TokenType::Arrow, "ARROW"}
    };

    auto it = names.find(type);

    if (it != names.end()) {
        return it->second;
    }

    return "UNKNOWN";
}

void printTokens(const std::vector<Token>& tokens) {
    std::cout
        << std::left
        << std::setw(18) << "TOKEN TYPE"
        << std::setw(20) << "LEXEME"
        << "LOCATION\n";

    std::cout << std::string(55, '-') << '\n';

    for (const auto& token : tokens) {
        std::cout
            << std::left
            << std::setw(18) << tokenTypeToString(token.type)
            << std::setw(20) << token.lexeme
            << token.location.line << ':'
            << token.location.column
            << '\n';
    }
}

int main() {
    const std::string source = R"(
        let age: number = 25;
        const name: string = "Anurag";

        function greet(name: string): void {
            return;
        }

        const add = (a: number, b: number): number => {
            return a + b;
        };

        let invalid = "unterminated"
        let result = add(10, 20);

        /* This comment is valid */
    )";

    Lexer lexer(source);

    const auto& tokens = lexer.tokenize();

    printTokens(tokens);

    const auto& errors = lexer.getErrors();

    if (!errors.empty()) {
        std::cout << "\nLexer Diagnostics\n";
        std::cout << "-----------------\n";

        for (const auto& error : errors) {
            std::cout
                << "Error at "
                << error.location.line << ':'
                << error.location.column
                << " - "
                << error.message
                << '\n';
        }
    } else {
        std::cout << "\nNo lexer errors found.\n";
    }

    return errors.empty() ? 0 : 1;
}

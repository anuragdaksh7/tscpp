
#pragma once

#include "lexer/token.hpp"

#include <string>
#include <string_view>
#include <vector>

struct LexerError {
    std::string message;
    SourceLocation location;
};

class Lexer {
  public:
    explicit Lexer(std::string_view source);

    std::vector<Token> tokenize();

    const std::vector<LexerError>& getErrors() const;

  private:
    std::string source;

    std::size_t current = 0;

    std::size_t line = 1;
    std::size_t column = 1;

    bool isAtEnd() const;
    char peek() const;
    char peekNext() const;
    char advance();

    bool match(char expected);

    Token makeToken(TokenType type);

    SourceLocation getLocation() const;

    void addError(const std::string& message, SourceLocation location);

    static bool isAlpha(char c);
    static bool isDigit(char c);
    static bool isAlphaNumeric(char c);
    static bool isWhitespace(char c);

    void skipWhitespace();
    void skipLineComment();
    void skipBlockComment();

    void scanIdentifier();
    void scanNumber();
    void scanString(char quote);

    void scanToken();

    TokenType identifierType(std::string& text) const;

    std::vector<Token> tokens;
    std::vector<LexerError> errors;

    std::size_t start = 0;
    std::size_t startLine = 1;
    std::size_t startColumn = 1;
};

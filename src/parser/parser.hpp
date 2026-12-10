#pragma once

#include "parser/ast.hpp"

#include <stdexcept>
#include <string>
#include <vector>

struct ParserError {
  std::string message;
  SourceLocation location;
};

class Parser {
  public:
    explicit Parser(const std::vector<Token>& tokens);

    Program parse();

    const std::vector<ParserError>& getErrors() const;

  private:
    const std::vector<Token>& tokens;
    std::size_t current = 0;

    std::vector<ParserError> errors;

    bool isAtEnd() const;
    const Token& peek() const;
    const Token& previous() const;
    const Token& advance();

    bool check(TokenType type) const;
    bool match(TokenType type);
    bool match(std::initializer_list<TokenType> types);

    const Token& consume(
      TokenType type,
      const std::string& message
    );

    void reportError(
      const std::string& message,
      const Token& token
    );

    void synchronize();

    StmtPtr declaration();
    StmtPtr variableDeclaration();
    StmtPtr functionDeclaration();

    StmtPtr statement();
    StmtPtr expressionStatement();
    StmtPtr ifStatement();
    StmtPtr whileStatement();
    StmtPtr returnStatement();
    // StmtPtr blockStatement();

    std::unique_ptr<BlockStmt> block();

    std::string typeAnnotation();

    ExprPtr expression();
    ExprPtr assignment();
    ExprPtr logicalOr();
    ExprPtr logicalAnd();
    ExprPtr equality();
    ExprPtr comparison();
    ExprPtr term();
    ExprPtr factor();
    ExprPtr unary();
    ExprPtr call();
    ExprPtr primary();

    ExprPtr finishCall(ExprPtr callee);
};

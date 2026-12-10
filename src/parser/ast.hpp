#pragma once

#include "lexer/token.hpp"

#include <memory>
#include <string>
#include <vector>
#include <utility>

struct Expr {
  virtual ~Expr() = default;
};

struct Stmt {
  virtual ~Stmt() = default;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct LiteralExpr : Expr {
  Token value;

  explicit LiteralExpr(Token value)
  : value(std::move(value)) {}
};

struct IdentifierExpr : Expr {
  Token name;

  explicit IdentifierExpr(Token name)
  : name(std::move(name)) {}
};

struct UnaryExpr : Expr {
  Token op;
  ExprPtr right;

  UnaryExpr(Token op, ExprPtr right)
  : op(std::move(op)), right(std::move(right)) {}
};

struct BinaryExpr : Expr {
  ExprPtr left;
  Token op;
  ExprPtr right;

  BinaryExpr(ExprPtr left, Token op, ExprPtr right)
  : left(std::move(left)),
    op(std::move(op)),
    right(std::move(right)) {}
};

struct AssignmentExpr : Expr {
  ExprPtr target;
  Token op;
  ExprPtr value;

  AssignmentExpr(ExprPtr target, Token op, ExprPtr value)
  : target(std::move(target)),
    op(std::move(op)),
    value(std::move(value)) {}
};

struct CallExpr : Expr {
  ExprPtr callee;
  std::vector<ExprPtr> arguments;

  CallExpr(ExprPtr callee, std::vector<ExprPtr> arguments)
  : callee(std::move(callee)),
    arguments(std::move(arguments)) {}
};

struct ExpressionStmt : Stmt {
  ExprPtr expression;

  explicit ExpressionStmt(ExprPtr expression)
  : expression(std::move(expression)) {}
};

struct VariableDecl : Stmt {
  Token keyword;
  Token name;
  std::string typeAnnotation;
  ExprPtr initializer;

  VariableDecl(
    Token keyword,
    Token name,
    std::string typeAnnotation,
    ExprPtr initializer
  )
  : keyword(std::move(keyword)),
    name(std::move(name)),
    typeAnnotation(std::move(typeAnnotation)),
    initializer(std::move(initializer)) {}
};

struct BlockStmt : Stmt {
  std::vector<StmtPtr> statements;

  explicit BlockStmt(std::vector<StmtPtr> statements)
  : statements(std::move(statements)) {}
};

struct IfStmt : Stmt {
  ExprPtr condition;
  StmtPtr thenBranch;
  StmtPtr elseBranch;

  IfStmt(
    ExprPtr condition,
    StmtPtr thenBranch,
    StmtPtr elseBranch
  )
  : condition(std::move(condition)),
    thenBranch(std::move(thenBranch)),
    elseBranch(std::move(elseBranch)) {}
};

struct WhileStmt : Stmt {
  ExprPtr condition;
  StmtPtr body;

  WhileStmt(ExprPtr condition, StmtPtr body)
  : condition(std::move(condition)),
    body(std::move(body)) {}
};

struct ReturnStmt : Stmt {
  Token keyword;
  ExprPtr value;

  ReturnStmt(Token keyword, ExprPtr value)
  : keyword(std::move(keyword)),
    value(std::move(value)) {}
};

struct Parameter {
  Token name;
  std::string typeAnnotation;
};

struct FunctionDecl : Stmt {
  Token name;
  std::vector<Parameter> parameters;
  std::string returnType;
  std::unique_ptr<BlockStmt> body;

  FunctionDecl(
    Token name,
    std::vector<Parameter> parameters,
    std::string returnType,
    std::unique_ptr<BlockStmt> body
  )
  : name(std::move(name)),
    parameters(std::move(parameters)),
    returnType(std::move(returnType)),
    body(std::move(body)) {}
};

struct Program {
  std::vector<StmtPtr> statements;
};

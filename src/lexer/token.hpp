#pragma once

#include <cstddef>
#include <string>
#include <utility>

enum class TokenType {
  EndOfFile,
  Unknown,

  Let,
  Const,
  Var,
  Function,
  Return,
  If,
  Else,
  While,
  For,
  True,
  False,

  NumberAType,
  StringType,
  BooleanType,
  VoidType,
  AnyType,

  Identifier,
  Number,
  String,

  Plus,
  Minus,
  Star,
  Slash,
  Percent,

  Equal,
  PlusEqual,
  MinusEqual,
  StarEqual,
  SlashEqual,

  EqualEqual,
  StrictEqual,
  NotEqual,
  StrictNotEqual,
  Less,
  Greater,
  LessEqual,
  GreaterEqual,

  And,
  Or,
  Not,

  Increment,
  Decrement,

  Colon,
  Semicolon,
  Comma,
  Dot,

  LeftParen,
  RightParen,
  LeftBrace,
  RightBrace,
  LeftBracket,
  RightBracket,

  Arrow
};

struct SourceLocation {
  std::size_t line = 1;
  std::size_t column = 1;
  std::size_t offset = 0;
};

struct Token {
  TokenType type = TokenType::Unknown;
  
  std::string lexeme;

  SourceLocation location;

  Token() = default;

  Token(
    TokenType type,
    std::string lexeme,
    SourceLocation location
  )
  : type(type),
    lexeme(std::move(lexeme)),
    location(location) {}
};


#include "lexer/lexer.hpp"

#include <cctype>
#include <utility>

Lexer::Lexer(std::string_view source)
    : source(source) {}

// --------------------------------------------------
// Character navigation
// --------------------------------------------------

bool Lexer::isAtEnd() const
{
  return current >= source.size();
}

char Lexer::peek() const
{
  return isAtEnd() ? '\0' : source[current];
}

char Lexer::peekNext() const
{
  return current + 1 >= source.size() ? '\0' : source[current + 1];
}

char Lexer::advance()
{
  if (isAtEnd())
  {
    return '\0';
  }

  char c = source[current++];

  if (c == '\n')
  {
    ++line;
    column = 1;
  }
  else
  {
    ++column;
  }

  return c;
}

bool Lexer::match(char expected)
{
  if (isAtEnd() || peek() != expected)
  {
    return false;
  }

  advance();
  return true;
}

// --------------------------------------------------
// Token creation and diagnostics
// --------------------------------------------------

SourceLocation Lexer::getLocation() const
{
  return {startLine, startColumn, start};
}

Token Lexer::makeToken(TokenType type)
{
  return Token(
      type,
      source.substr(start, current - start),
      getLocation());
}

void Lexer::addError(
    const std::string &message,
    SourceLocation location)
{
  errors.push_back({message, location});
}

const std::vector<LexerError> &Lexer::getErrors() const
{
  return errors;
}

// --------------------------------------------------
// Character classification
// --------------------------------------------------

bool Lexer::isAlpha(char c)
{
  const auto ch = static_cast<unsigned char>(c);
  return std::isalpha(ch) || c == '_' || c == '$';
}

bool Lexer::isDigit(char c)
{
  return std::isdigit(static_cast<unsigned char>(c));
}

bool Lexer::isAlphaNumeric(char c)
{
  return isAlpha(c) || isDigit(c);
}

bool Lexer::isWhitespace(char c)
{
  return std::isspace(static_cast<unsigned char>(c));
}

// --------------------------------------------------
// Whitespace and comments
// --------------------------------------------------

void Lexer::skipLineComment()
{
  while (!isAtEnd() && peek() != '\n')
  {
    advance();
  }
}

void Lexer::skipBlockComment()
{
  while (!isAtEnd())
  {
    if (peek() == '*' && peekNext() == '/')
    {
      advance();
      advance();
      return;
    }

    advance();
  }

  addError(
      "Unterminated block comment",
      getLocation());
}

void Lexer::skipWhitespace()
{
  while (!isAtEnd())
  {
    if (isWhitespace(peek()))
    {
      advance();
      continue;
    }

    if (peek() == '/' && peekNext() == '/')
    {
      advance();
      advance();
      skipLineComment();
      continue;
    }

    if (peek() == '/' && peekNext() == '*')
    {
      start = current;
      startLine = line;
      startColumn = column;

      advance();
      advance();

      skipBlockComment();
      continue;
    }

    break;
  }
}

// --------------------------------------------------
// Keyword recognition
// --------------------------------------------------

TokenType Lexer::identifierType(std::string &text) const
{
  if (text == "let")
    return TokenType::Let;
  if (text == "const")
    return TokenType::Const;
  if (text == "var")
    return TokenType::Var;
  if (text == "function")
    return TokenType::Function;
  if (text == "return")
    return TokenType::Return;
  if (text == "if")
    return TokenType::If;
  if (text == "else")
    return TokenType::Else;
  if (text == "while")
    return TokenType::While;
  if (text == "for")
    return TokenType::For;

  if (text == "true")
    return TokenType::True;
  if (text == "false")
    return TokenType::False;

  if (text == "number")
    return TokenType::NumberAType;
  if (text == "string")
    return TokenType::StringType;
  if (text == "boolean")
    return TokenType::BooleanType;
  if (text == "void")
    return TokenType::VoidType;
  if (text == "any")
    return TokenType::AnyType;

  return TokenType::Identifier;
}

// --------------------------------------------------
// Identifier scanning
// --------------------------------------------------

void Lexer::scanIdentifier()
{
  while (isAlphaNumeric(peek()))
  {
    advance();
  }

  std::string text = source.substr(start, current - start);

  tokens.push_back(makeToken(identifierType(text)));
}

// --------------------------------------------------
// Number scanning
// --------------------------------------------------

void Lexer::scanNumber()
{
  while (isDigit(peek()))
  {
    advance();
  }

  if (peek() == '.' && isDigit(peekNext()))
  {
    advance();

    while (isDigit(peek()))
    {
      advance();
    }
  }

  tokens.push_back(makeToken(TokenType::Number));
}

// --------------------------------------------------
// String scanning
// --------------------------------------------------

void Lexer::scanString(char quote)
{
  bool terminated = false;

  while (!isAtEnd())
  {
    if (peek() == quote)
    {
      advance();
      terminated = true;
      break;
    }

    if (peek() == '\n')
    {
      break;
    }

    if (peek() == '\\')
    {
      advance();

      if (isAtEnd() || peek() == '\n')
      {
        break;
      }

      advance();
      continue;
    }

    advance();
  }

  if (!terminated)
  {
    addError(
        "Unterminated string literal",
        getLocation());

    tokens.push_back(makeToken(TokenType::Unknown));
    return;
  }

  tokens.push_back(makeToken(TokenType::String));
}

// --------------------------------------------------
// Token scanning
// --------------------------------------------------

void Lexer::scanToken()
{
  char c = advance();

  switch (c)
  {
  case '+':
    if (match('+'))
    {
      tokens.push_back(makeToken(TokenType::Increment));
    }
    else if (match('='))
    {
      tokens.push_back(makeToken(TokenType::PlusEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Plus));
    }
    break;

  case '-':
    if (match('-'))
    {
      tokens.push_back(makeToken(TokenType::Decrement));
    }
    else if (match('='))
    {
      tokens.push_back(makeToken(TokenType::MinusEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Minus));
    }
    break;

  case '*':
    if (match('='))
    {
      tokens.push_back(makeToken(TokenType::StarEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Star));
    }
    break;

  case '/':
    if (match('='))
    {
      tokens.push_back(makeToken(TokenType::SlashEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Slash));
    }
    break;

  case '%':
    tokens.push_back(makeToken(TokenType::Percent));
    break;

  case '=':
    if (match('='))
    {
      if (match('='))
      {
        tokens.push_back(makeToken(TokenType::StrictEqual));
      }
      else
      {
        tokens.push_back(makeToken(TokenType::EqualEqual));
      }
    }
    else if (match('>'))
    {
      tokens.push_back(makeToken(TokenType::Arrow));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Equal));
    }
    break;

  case '!':
    if (match('='))
    {
      if (match('='))
      {
        tokens.push_back(makeToken(TokenType::StrictNotEqual));
      }
      else
      {
        tokens.push_back(makeToken(TokenType::NotEqual));
      }
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Not));
    }
    break;

  case '<':
    if (match('='))
    {
      tokens.push_back(makeToken(TokenType::LessEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Less));
    }
    break;

  case '>':
    if (match('='))
    {
      tokens.push_back(makeToken(TokenType::GreaterEqual));
    }
    else
    {
      tokens.push_back(makeToken(TokenType::Greater));
    }
    break;

  case '&':
    if (match('&'))
    {
      tokens.push_back(makeToken(TokenType::And));
    }
    else
    {
      addError("Unexpected character '&'", getLocation());
      tokens.push_back(makeToken(TokenType::Unknown));
    }
    break;

  case '|':
    if (match('|'))
    {
      tokens.push_back(makeToken(TokenType::Or));
    }
    else
    {
      addError("Unexpected character '|'", getLocation());
      tokens.push_back(makeToken(TokenType::Unknown));
    }
    break;

  case ':':
    tokens.push_back(makeToken(TokenType::Colon));
    break;

  case ';':
    tokens.push_back(makeToken(TokenType::Semicolon));
    break;

  case ',':
    tokens.push_back(makeToken(TokenType::Comma));
    break;

  case '.':
    tokens.push_back(makeToken(TokenType::Dot));
    break;

  case '(':
    tokens.push_back(makeToken(TokenType::LeftParen));
    break;

  case ')':
    tokens.push_back(makeToken(TokenType::RightParen));
    break;

  case '{':
    tokens.push_back(makeToken(TokenType::LeftBrace));
    break;

  case '}':
    tokens.push_back(makeToken(TokenType::RightBrace));
    break;

  case '[':
    tokens.push_back(makeToken(TokenType::LeftBracket));
    break;

  case ']':
    tokens.push_back(makeToken(TokenType::RightBracket));
    break;

  case '"':
  case '\'':
    scanString(c);
    break;

  default:
    if (isDigit(c))
    {
      scanNumber();
    }
    else if (isAlpha(c))
    {
      scanIdentifier();
    }
    else
    {
      addError(
          "Unexpected character",
          getLocation());

      tokens.push_back(makeToken(TokenType::Unknown));
    }
    break;
  }
}

// --------------------------------------------------
// Main tokenizer
// --------------------------------------------------

std::vector<Token> Lexer::tokenize()
{
  current = 0;
  line = 1;
  column = 1;

  start = 0;
  startLine = 1;
  startColumn = 1;

  tokens.clear();
  errors.clear();

  while (!isAtEnd())
  {
    skipWhitespace();

    if (isAtEnd())
    {
      break;
    }

    start = current;
    startLine = line;
    startColumn = column;

    scanToken();
  }

  tokens.emplace_back(
      TokenType::EndOfFile,
      "",
      SourceLocation{line, column, current});

  return tokens;
}

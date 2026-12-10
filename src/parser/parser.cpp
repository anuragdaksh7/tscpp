
#include "parser/parser.hpp"

#include <utility>

Parser::Parser(const std::vector<Token>& tokens)
    : tokens(tokens) {}

bool Parser::isAtEnd() const {
    return peek().type == TokenType::EndOfFile;
}

const Token& Parser::peek() const {
    return tokens[current];
}

const Token& Parser::previous() const {
    return tokens[current - 1];
}

const Token& Parser::advance() {
    if (!isAtEnd()) {
        ++current;
    }

    return previous();
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) {
        return type == TokenType::EndOfFile;
    }

    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (!check(type)) {
        return false;
    }

    advance();
    return true;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }

    return false;
}

const Token& Parser::consume(
    TokenType type,
    const std::string& message
) {
    if (check(type)) {
        return advance();
    }

    throw std::runtime_error(message);
}

void Parser::reportError(
    const std::string& message,
    const Token& token
) {
    errors.push_back({
        message,
        token.location
    });
}

const std::vector<ParserError>& Parser::getErrors() const {
    return errors;
}

void Parser::synchronize() {
    if (!isAtEnd()) {
        advance();
    }

    while (!isAtEnd()) {
        if (previous().type == TokenType::Semicolon) {
            return;
        }

        switch (peek().type) {
            case TokenType::Function:
            case TokenType::Let:
            case TokenType::Const:
            case TokenType::Var:
            case TokenType::If:
            case TokenType::While:
            case TokenType::Return:
                return;

            default:
                advance();
                break;
        }
    }
}

Program Parser::parse() {
    current = 0;
    errors.clear();

    Program program;

    while (!isAtEnd()) {
        StmtPtr stmt = declaration();

        if (stmt) {
            program.statements.push_back(std::move(stmt));
        }
    }

    return program;
}

StmtPtr Parser::declaration() {
    try {
        if (match(TokenType::Function)) {
            return functionDeclaration();
        }

        if (match({
            TokenType::Let,
            TokenType::Const,
            TokenType::Var
        })) {
            return variableDeclaration();
        }

        return statement();
    } catch (const std::runtime_error& error) {
        reportError(error.what(), peek());
        synchronize();
        return nullptr;
    }
}

StmtPtr Parser::variableDeclaration() {
    Token keyword = previous();

    Token name = consume(
        TokenType::Identifier,
        "Expected variable name"
    );

    std::string type;

    if (match(TokenType::Colon)) {
        type = typeAnnotation();
    }

    ExprPtr initializer;

    if (match(TokenType::Equal)) {
        initializer = expression();
    }

    if (keyword.type == TokenType::Const && !initializer) {
        throw std::runtime_error(
            "Constant declaration requires an initializer"
        );
    }

    consume(
        TokenType::Semicolon,
        "Expected ';' after variable declaration"
    );

    return std::make_unique<VariableDecl>(
        std::move(keyword),
        std::move(name),
        std::move(type),
        std::move(initializer)
    );
}

StmtPtr Parser::functionDeclaration() {
    Token name = consume(
        TokenType::Identifier,
        "Expected function name"
    );

    consume(
        TokenType::LeftParen,
        "Expected '(' after function name"
    );

    std::vector<Parameter> parameters;

    if (!check(TokenType::RightParen)) {
        do {
            Token paramName = consume(
                TokenType::Identifier,
                "Expected parameter name"
            );

            std::string paramType;

            if (match(TokenType::Colon)) {
                paramType = typeAnnotation();
            }

            parameters.push_back({
                std::move(paramName),
                std::move(paramType)
            });

        } while (match(TokenType::Comma));
    }

    consume(
        TokenType::RightParen,
        "Expected ')' after parameters"
    );

    std::string returnType;

    if (match(TokenType::Colon)) {
        returnType = typeAnnotation();
    }

    consume(
        TokenType::LeftBrace,
        "Expected '{' before function body"
    );

    auto body = block();

    return std::make_unique<FunctionDecl>(
        std::move(name),
        std::move(parameters),
        std::move(returnType),
        std::move(body)
    );
}

StmtPtr Parser::statement() {
    if (match(TokenType::If)) {
        return ifStatement();
    }

    if (match(TokenType::While)) {
        return whileStatement();
    }

    if (match(TokenType::Return)) {
        return returnStatement();
    }

    if (match(TokenType::LeftBrace)) {
        return block();
    }

    return expressionStatement();
}

StmtPtr Parser::expressionStatement() {
    ExprPtr expr = expression();

    consume(
        TokenType::Semicolon,
        "Expected ';' after expression"
    );

    return std::make_unique<ExpressionStmt>(
        std::move(expr)
    );
}

StmtPtr Parser::ifStatement() {
    consume(
        TokenType::LeftParen,
        "Expected '(' after 'if'"
    );

    ExprPtr condition = expression();

    consume(
        TokenType::RightParen,
        "Expected ')' after if condition"
    );

    StmtPtr thenBranch = statement();

    StmtPtr elseBranch;

    if (match(TokenType::Else)) {
        elseBranch = statement();
    }

    return std::make_unique<IfStmt>(
        std::move(condition),
        std::move(thenBranch),
        std::move(elseBranch)
    );
}

StmtPtr Parser::whileStatement() {
    consume(
        TokenType::LeftParen,
        "Expected '(' after 'while'"
    );

    ExprPtr condition = expression();

    consume(
        TokenType::RightParen,
        "Expected ')' after while condition"
    );

    StmtPtr body = statement();

    return std::make_unique<WhileStmt>(
        std::move(condition),
        std::move(body)
    );
}

StmtPtr Parser::returnStatement() {
    Token keyword = previous();

    ExprPtr value;

    if (!check(TokenType::Semicolon)) {
        value = expression();
    }

    consume(
        TokenType::Semicolon,
        "Expected ';' after return value"
    );

    return std::make_unique<ReturnStmt>(
        std::move(keyword),
        std::move(value)
    );
}

// StmtPtr Parser::blockStatement() {
//     return std::make_unique<BlockStmt>(block()->statements);
// }

std::unique_ptr<BlockStmt> Parser::block() {
    std::vector<StmtPtr> statements;

    while (
        !check(TokenType::RightBrace) &&
        !isAtEnd()
    ) {
        StmtPtr stmt = declaration();

        if (stmt) {
            statements.push_back(std::move(stmt));
        }
    }

    consume(
        TokenType::RightBrace,
        "Expected '}' after block"
    );

    return std::make_unique<BlockStmt>(
        std::move(statements)
    );
}

std::string Parser::typeAnnotation() {
    if (!match({
        TokenType::NumberAType,
        TokenType::StringType,
        TokenType::BooleanType,
        TokenType::VoidType,
        TokenType::AnyType,
        TokenType::Identifier
    })) {
        throw std::runtime_error(
            "Expected type annotation"
        );
    }

    return previous().lexeme;
}

ExprPtr Parser::expression() {
    return assignment();
}

ExprPtr Parser::assignment() {
    ExprPtr expr = logicalOr();

    if (match({
        TokenType::Equal,
        TokenType::PlusEqual,
        TokenType::MinusEqual,
        TokenType::StarEqual,
        TokenType::SlashEqual
    })) {
        Token op = previous();

        ExprPtr value = assignment();

        if (!dynamic_cast<IdentifierExpr*>(expr.get())) {
            throw std::runtime_error(
                "Invalid assignment target"
            );
        }

        return std::make_unique<AssignmentExpr>(
            std::move(expr),
            std::move(op),
            std::move(value)
        );
    }

    return expr;
}

ExprPtr Parser::logicalOr() {
    ExprPtr expr = logicalAnd();

    while (match(TokenType::Or)) {
        Token op = previous();

        ExprPtr right = logicalAnd();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::logicalAnd() {
    ExprPtr expr = equality();

    while (match(TokenType::And)) {
        Token op = previous();

        ExprPtr right = equality();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::equality() {
    ExprPtr expr = comparison();

    while (match({
        TokenType::EqualEqual,
        TokenType::StrictEqual,
        TokenType::NotEqual,
        TokenType::StrictNotEqual
    })) {
        Token op = previous();

        ExprPtr right = comparison();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::comparison() {
    ExprPtr expr = term();

    while (match({
        TokenType::Greater,
        TokenType::GreaterEqual,
        TokenType::Less,
        TokenType::LessEqual
    })) {
        Token op = previous();

        ExprPtr right = term();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::term() {
    ExprPtr expr = factor();

    while (match({
        TokenType::Plus,
        TokenType::Minus
    })) {
        Token op = previous();

        ExprPtr right = factor();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::factor() {
    ExprPtr expr = unary();

    while (match({
        TokenType::Star,
        TokenType::Slash,
        TokenType::Percent
    })) {
        Token op = previous();

        ExprPtr right = unary();

        expr = std::make_unique<BinaryExpr>(
            std::move(expr),
            std::move(op),
            std::move(right)
        );
    }

    return expr;
}

ExprPtr Parser::unary() {
    if (match({
        TokenType::Not,
        TokenType::Minus,
        TokenType::Plus,
        TokenType::Increment,
        TokenType::Decrement
    })) {
        Token op = previous();

        ExprPtr right = unary();

        return std::make_unique<UnaryExpr>(
            std::move(op),
            std::move(right)
        );
    }

    return call();
}

ExprPtr Parser::call() {
    ExprPtr expr = primary();

    while (true) {
        if (match(TokenType::LeftParen)) {
            expr = finishCall(std::move(expr));
        } else if (match({
            TokenType::Increment,
            TokenType::Decrement
        })) {
            Token op = previous();

            expr = std::make_unique<UnaryExpr>(
                std::move(op),
                std::move(expr)
            );
        } else {
            break;
        }
    }

    return expr;
}

ExprPtr Parser::finishCall(ExprPtr callee) {
    std::vector<ExprPtr> arguments;

    if (!check(TokenType::RightParen)) {
        do {
            if (arguments.size() >= 255) {
                throw std::runtime_error(
                    "Cannot have more than 255 arguments"
                );
            }

            arguments.push_back(expression());

        } while (match(TokenType::Comma));
    }

    consume(
        TokenType::RightParen,
        "Expected ')' after function arguments"
    );

    return std::make_unique<CallExpr>(
        std::move(callee),
        std::move(arguments)
    );
}

// --------------------------------------------------
// Primary expressions
// --------------------------------------------------

ExprPtr Parser::primary() {
    if (match({
        TokenType::True,
        TokenType::False,
        TokenType::Number,
        TokenType::String
    })) {
        return std::make_unique<LiteralExpr>(
            previous()
        );
    }

    if (match(TokenType::Identifier)) {
        return std::make_unique<IdentifierExpr>(
            previous()
        );
    }

    if (match(TokenType::LeftParen)) {
        ExprPtr expr = expression();

        consume(
            TokenType::RightParen,
            "Expected ')' after expression"
        );

        return expr;
    }

    throw std::runtime_error(
        "Expected expression"
    );
}

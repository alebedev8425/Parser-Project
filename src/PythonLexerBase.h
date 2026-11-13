#ifndef PYTHON_LEXER_BASE_H
#define PYTHON_LEXER_BASE_H

#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "antlr4-runtime.h"

// Base class for the generated PythonLexer (see `superClass` in PythonLexer.g4).
// Tracks the indentation stack a regular expression cannot, rewriting the token
// stream so the parser sees explicit INDENT / DEDENT tokens.
class PythonLexerBase : public antlr4::Lexer {
public:
    explicit PythonLexerBase(antlr4::CharStream *input);

    // Width of a tab stop, in columns, when measuring indentation
    static constexpr std::size_t TAB_WIDTH = 8;

    std::unique_ptr<antlr4::Token> nextToken() override;
    void reset() override;

private:
    // Resolve NEWLINE / INDENT / DEDENT token types from the vocabulary by name
    void resolveTokenTypes();

    // Pull tokens from the generated lexer until _pending holds at least one
    void fillPending();

    // Handle one NEWLINE: blank-line skipping plus INDENT / DEDENT. Returns false
    // when the caller should carry on with the token written back into `token`.
    bool handleNewline(std::unique_ptr<antlr4::Token> &token);

    // Emit the INDENT / DEDENT tokens needed to move to column `indent`
    void adjustIndentation(std::size_t indent, antlr4::Token *position);

    // Columns of leading whitespace carried by a NEWLINE token
    static std::size_t measureIndentation(const std::string &newlineText);

    // Track (), [] and {} nesting so newlines inside them can be ignored
    void trackBrackets(const antlr4::Token *token);

    // Build a synthetic token positioned at `position`
    std::unique_ptr<antlr4::Token> makeToken(std::size_t type,
                                             const std::string &text,
                                             antlr4::Token *position);

    // Push a token onto the output queue, remembering the last real token
    void enqueue(std::unique_ptr<antlr4::Token> token);

    std::deque<std::unique_ptr<antlr4::Token>> _pending;
    std::vector<std::size_t> _indents{0};
    std::size_t _bracketDepth = 0;
    std::size_t _lastRealTokenType = antlr4::Token::INVALID_TYPE;

    bool _typesResolved = false;
    std::size_t _newlineType = antlr4::Token::INVALID_TYPE;
    std::size_t _indentType = antlr4::Token::INVALID_TYPE;
    std::size_t _dedentType = antlr4::Token::INVALID_TYPE;
};

#endif // PYTHON_LEXER_BASE_H

#include "PythonLexerBase.h"

#include <stdexcept>
#include <string_view>
#include <utility>

using antlr4::CharStream;
using antlr4::Token;

PythonLexerBase::PythonLexerBase(CharStream *input) : antlr4::Lexer(input) {}

void PythonLexerBase::reset() {
    antlr4::Lexer::reset();
    _pending.clear();
    _indents.assign(1, 0);
    _bracketDepth = 0;
    _lastRealTokenType = Token::INVALID_TYPE;
}

void PythonLexerBase::resolveTokenTypes() {
    if (_typesResolved) {
        return;
    }
    // Looked up by name so this file never includes the generated header
    const antlr4::dfa::Vocabulary &vocabulary = getVocabulary();
    for (std::size_t type = 1; type <= vocabulary.getMaxTokenType(); ++type) {
        const std::string_view name = vocabulary.getSymbolicName(type);
        if (name == "NEWLINE") {
            _newlineType = type;
        } else if (name == "INDENT") {
            _indentType = type;
        } else if (name == "DEDENT") {
            _dedentType = type;
        }
    }
    if (_newlineType == Token::INVALID_TYPE || _indentType == Token::INVALID_TYPE ||
        _dedentType == Token::INVALID_TYPE) {
        throw std::runtime_error(
            "PythonLexerBase: the grammar must define NEWLINE, INDENT and DEDENT tokens");
    }
    _typesResolved = true;
}

std::unique_ptr<Token> PythonLexerBase::nextToken() {
    resolveTokenTypes();
    if (_pending.empty()) {
        fillPending();
    }
    std::unique_ptr<Token> token = std::move(_pending.front());
    _pending.pop_front();
    return token;
}

void PythonLexerBase::fillPending() {
    std::unique_ptr<Token> token = antlr4::Lexer::nextToken();

    while (true) {
        const std::size_t type = token->getType();

        if (type == Token::EOF) {
            // Close the file: a final NEWLINE if the source lacked one, then one
            // DEDENT per still-open indentation level.
            if (_lastRealTokenType != Token::INVALID_TYPE &&
                _lastRealTokenType != _newlineType) {
                enqueue(makeToken(_newlineType, "\n", token.get()));
            }
            adjustIndentation(0, token.get());
            enqueue(std::move(token));
            return;
        }

        if (type == _newlineType) {
            if (handleNewline(token)) {
                return;
            }
            continue;  // handleNewline() put a different token in `token`
        }

        trackBrackets(token.get());
        enqueue(std::move(token));
        return;
    }
}

bool PythonLexerBase::handleNewline(std::unique_ptr<Token> &token) {
    // Inside brackets a line break is just whitespace (implicit line joining)
    if (_bracketDepth > 0) {
        token = antlr4::Lexer::nextToken();
        return false;
    }

    const std::size_t indent = measureIndentation(token->getText());

    // Look past comments and other hidden tokens to find the next real token
    std::deque<std::unique_ptr<Token>> hidden;
    std::unique_ptr<Token> lookahead = antlr4::Lexer::nextToken();
    while (lookahead->getChannel() != Token::DEFAULT_CHANNEL &&
           lookahead->getType() != Token::EOF) {
        hidden.push_back(std::move(lookahead));
        lookahead = antlr4::Lexer::nextToken();
    }

    // A line holding only whitespace and/or a comment carries no syntax, so it
    // produces neither a NEWLINE nor an indentation change.
    if (lookahead->getType() == _newlineType || lookahead->getType() == Token::EOF) {
        for (auto &hiddenToken : hidden) {
            enqueue(std::move(hiddenToken));
        }
        token = std::move(lookahead);
        return false;
    }

    enqueue(std::move(token));
    adjustIndentation(indent, lookahead.get());
    for (auto &hiddenToken : hidden) {
        enqueue(std::move(hiddenToken));
    }
    trackBrackets(lookahead.get());
    enqueue(std::move(lookahead));
    return true;
}

void PythonLexerBase::adjustIndentation(std::size_t indent, Token *position) {
    if (indent > _indents.back()) {
        _indents.push_back(indent);
        enqueue(makeToken(_indentType, "<INDENT>", position));
        return;
    }
    while (indent < _indents.back()) {
        _indents.pop_back();
        enqueue(makeToken(_dedentType, "<DEDENT>", position));
    }
    if (indent != _indents.back()) {
        // e.g. a block closed back to column 2 when only 0 and 4 were open
        getErrorListenerDispatch().syntaxError(
            this, position, position->getLine(), position->getCharPositionInLine(),
            "unindent does not match any outer indentation level", nullptr);
        _indents.push_back(indent);
    }
}

std::size_t PythonLexerBase::measureIndentation(const std::string &newlineText) {
    // The NEWLINE rule swallows the line terminator plus the next line's leading
    // whitespace, so everything after the last line break is that indentation.
    const std::size_t lastBreak = newlineText.find_last_of("\r\n");
    const std::size_t start = (lastBreak == std::string::npos) ? 0 : lastBreak + 1;

    std::size_t columns = 0;
    for (std::size_t i = start; i < newlineText.size(); ++i) {
        if (newlineText[i] == '\t') {
            columns += TAB_WIDTH - (columns % TAB_WIDTH);  // advance to next tab stop
        } else {
            columns += 1;
        }
    }
    return columns;
}

void PythonLexerBase::trackBrackets(const antlr4::Token *token) {
    if (token->getChannel() != Token::DEFAULT_CHANNEL) {
        return;
    }
    const std::string text = token->getText();
    if (text == "(" || text == "[" || text == "{") {
        _bracketDepth += 1;
    } else if (text == ")" || text == "]" || text == "}") {
        if (_bracketDepth > 0) {
            _bracketDepth -= 1;
        }
    }
}

std::unique_ptr<Token> PythonLexerBase::makeToken(std::size_t type, const std::string &text,
                                                  Token *position) {
    const std::size_t start = position->getStartIndex();
    return _factory->create({this, _input}, type, text, Token::DEFAULT_CHANNEL, start, start,
                            position->getLine(), position->getCharPositionInLine());
}

void PythonLexerBase::enqueue(std::unique_ptr<Token> token) {
    if (token->getChannel() == Token::DEFAULT_CHANNEL) {
        _lastRealTokenType = token->getType();
    }
    _pending.push_back(std::move(token));
}

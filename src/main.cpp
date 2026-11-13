// Command line driver for the CS 4450 Python parser.
// usage: pyparse <file.py> [--tokens] [--tree] [--quiet]

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "antlr4-runtime.h"

#include "PythonLexer.h"
#include "PythonParser.h"

namespace {

// Collects lexer and parser errors so the driver can count them and set its exit status
class ErrorCollector : public antlr4::BaseErrorListener {
public:
    void syntaxError(antlr4::Recognizer * /*recognizer*/, antlr4::Token * /*offendingSymbol*/,
                     size_t line, size_t charPositionInLine, const std::string &msg,
                     std::exception_ptr /*e*/) override {
        _messages.push_back("line " + std::to_string(line) + ":" +
                            std::to_string(charPositionInLine) + "  " + msg);
    }

    const std::vector<std::string> &messages() const { return _messages; }

private:
    std::vector<std::string> _messages;
};

// Make whitespace visible when a token's text is printed on one line
std::string escape(const std::string &text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:   out += c;     break;
        }
    }
    return out;
}

// Synthetic tokens carry placeholder text like "<INDENT>" that only repeats the name
bool hasInterestingText(const std::string &name, const std::string &text) {
    return !text.empty() && text != "<" + name + ">";
}

std::string tokenName(const antlr4::Lexer &lexer, const antlr4::Token *token) {
    if (token->getType() == antlr4::Token::EOF) {
        return "EOF";
    }
    return std::string(lexer.getVocabulary().getSymbolicName(token->getType()));
}

void printTokens(antlr4::Lexer &lexer, antlr4::CommonTokenStream &tokens) {
    std::cout << "=== Token stream ===\n";
    for (const antlr4::Token *token : tokens.getTokens()) {
        const std::string name = tokenName(lexer, token);
        std::cout << "  " << token->getLine() << ":" << token->getCharPositionInLine() << "\t"
                  << name;
        if (hasInterestingText(name, token->getText())) {
            std::cout << "\t'" << escape(token->getText()) << "'";
        }
        if (token->getChannel() == antlr4::Token::HIDDEN_CHANNEL) {
            std::cout << "\t(hidden)";
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}

// Print the parse tree one node per line, indented with box characters
void printTree(antlr4::tree::ParseTree *node, const antlr4::Parser &parser,
               const antlr4::Lexer &lexer, const std::string &prefix = "",
               bool isLast = true, bool isRoot = true) {
    std::cout << prefix;
    if (!isRoot) {
        std::cout << (isLast ? "`-- " : "|-- ");
    }

    if (const auto *rule = dynamic_cast<antlr4::RuleContext *>(node)) {
        std::cout << parser.getRuleNames()[rule->getRuleIndex()] << "\n";
    } else if (const auto *terminal = dynamic_cast<antlr4::tree::TerminalNode *>(node)) {
        const antlr4::Token *token = terminal->getSymbol();
        const std::string name = tokenName(lexer, token);
        std::cout << name;
        if (hasInterestingText(name, token->getText())) {
            std::cout << " '" << escape(token->getText()) << "'";
        }
        std::cout << "\n";
        return;
    } else {
        std::cout << node->getText() << "\n";
        return;
    }

    const std::string childPrefix = isRoot ? "" : prefix + (isLast ? "    " : "|   ");
    const std::size_t count = node->children.size();
    for (std::size_t i = 0; i < count; ++i) {
        printTree(node->children[i], parser, lexer, childPrefix, i + 1 == count, false);
    }
}

}  // namespace

int main(int argc, char *argv[]) {
    std::string path;
    bool showTokens = false;
    bool indentedTree = false;
    bool quiet = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--tokens") {
            showTokens = true;
        } else if (arg == "--tree") {
            indentedTree = true;
        } else if (arg == "--quiet") {
            quiet = true;
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "usage: pyparse <file.py> [--tokens] [--tree] [--quiet]\n";
            return 0;
        } else if (path.empty()) {
            path = arg;
        } else {
            std::cerr << "pyparse: unexpected argument '" << arg << "'\n";
            return 2;
        }
    }

    if (path.empty()) {
        std::cerr << "usage: pyparse <file.py> [--tokens] [--tree] [--quiet]\n";
        return 2;
    }

    std::ifstream source(path);
    if (!source) {
        std::cerr << "pyparse: cannot open '" << path << "'\n";
        return 2;
    }

    antlr4::ANTLRInputStream input(source);
    input.name = path;

    ErrorCollector errors;

    PythonLexer lexer(&input);
    lexer.removeErrorListeners();
    lexer.addErrorListener(&errors);

    antlr4::CommonTokenStream tokens(&lexer);
    tokens.fill();

    if (showTokens) {
        printTokens(lexer, tokens);
    }

    PythonParser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&errors);

    antlr4::tree::ParseTree *tree = parser.file_input();

    if (!quiet) {
        std::cout << "=== Parse tree: " << path << " ===\n";
        if (indentedTree) {
            printTree(tree, parser, lexer);
        } else {
            // Parenthesized form is the default output
            std::cout << tree->toStringTree(&parser, true) << "\n";
        }
        std::cout << "\n";
    }

    if (errors.messages().empty()) {
        std::cout << "OK: '" << path << "' parsed with no errors.\n";
        return 0;
    }

    std::cout << "FAILED: " << errors.messages().size() << " error(s) in '" << path << "'\n";
    for (const std::string &message : errors.messages()) {
        std::cout << "  " << message << "\n";
    }
    return 1;
}

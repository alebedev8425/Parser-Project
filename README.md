# Parser-Project: Python 3 parser built with ANTLR 4 (C++)

CS 4450 Parser Project. This repository contains a parser for a subset of
Python 3, written as an ANTLR 4 grammar and driven by a small C++ program that
prints the resulting parse tree.

## The parser currently supports

- **Deliverable 1:** arithmetic `+ - * / %`, assignment `= += -= *= /=`
- **Deliverable 2:** `if` / `elif` / `else`, comparisons `< <= > >= == !=`, `and` / `or` / `not`
- **Deliverable 3:** `while` and `for` loops, nested structures, `#` comments

The parser also has to account for the fact Python is indentation sensitive.
Therefore, the lexer also tracks an indentation stack and produces `INDENT` and `DEDENT`
tokens mapping indentation for conditional statements and loops.

## Team members

- Derek Nissen
- Alex Lebedev
- Tanner Kuchar
- Ashton Wooster
- Carter Cox

## Requirements

| Requirement | Version used | Notes |
| --- | --- | --- |
| C++ compiler | C++17 (AppleClang 17 / GCC 9+ / MSVC 2019+) | Any C++17 compiler works |
| CMake | 3.22 or newer | `brew install cmake`, `apt install cmake`, or cmake.org |
| Ninja | any recent version | `brew install ninja`, `apt install ninja-build`, or `winget install Ninja-build.Ninja` |
| Java runtime | 11 or newer | Only needed to run the ANTLR tool (a `.jar`) |
| ANTLR | 4.13.2 | Tool jar **and** C++ runtime are downloaded automatically |

Nothing else has to be installed. The first CMake configure step:

1. downloads `tools/antlr-4.13.2-complete.jar` if it is not already there, and
2. downloads the ANTLR C++ runtime inside `build/` to be compiled later.

## Building

From the repository root:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

## How to run the parser

```sh
./build/pyparse <file.py> [--tokens] [--tree] [--quiet]
```

| Flag | Effect |
| --- | --- |
| _(none)_ | print the parenthesized parse tree |
| `--tokens` | also dump the token stream, hidden tokens included |
| `--tree` | print the tree as an indented tree instead |
| `--quiet` | print only the pass/fail result |

Exit status is `0` when the file parses cleanly and `1` when any lexical or
syntax error is reported.

### Example

```sh
./build/pyparse tests/project_deliverable_1.py --tree
```

```
=== Parse tree: tests/project_deliverable_1.py ===
file_input
|-- statement
|   |-- simple_statement
|   |   `-- assignment
|   |       |-- target
|   |       |   `-- NAME 'assign1'
|   |       |-- assign_op
|   |       |   `-- ASSIGN '='
|   |       `-- test
...
OK: 'tests/project_deliverable_1.py' parsed with no errors.
```

Seeing an error reported:

```sh
./build/pyparse tests/errors/bad_syntax.py
```

## Running the tests

Every `.py` file under `tests/` parses cleanly.

```sh
ctest --test-dir build --output-on-failure
```

`tests/errors/` holds files that are designed to fail parsing.

## Repository layout

```
grammar/PythonLexer.g4     token rules and the INDENT/DEDENT declaration
grammar/PythonParser.g4    grammar rules (the CFG)
src/PythonLexerBase.cpp    indentation stack, blank-line and bracket handling
src/main.cpp               command line driver and parse-tree printer
tests/                     Python inputs that must parse
tests/errors/              Python inputs that must fail parsing
tools/                     the ANTLR tool jar (downloaded, not committed)
```

## How the grammar works

### Expressions and order of operations 

The rules are organized in order of precedence.  The parser will group lower items before higher ones,
exactly matching Python precedence.

```
test        ->  or_test
or_test     ->  and_test ( 'or' and_test )*
and_test    ->  not_test ( 'and' not_test )*
not_test    ->  'not' not_test | comparison
comparison  ->  expression ( ('<' | '<=' | '>' | '>=' | '==' | '!=') expression )*
expression  ->  term ( ('+' | '-') term )*
term        ->  factor ( ('*' | '/' | '%') factor )*
factor      ->  '+' factor | '-' factor | atom
atom        ->  NAME | call | NUMBER | STRING | True | False | None | list | '(' test ')'
```

### Statements 

```
statement        ->  simple_statement NEWLINE | if_statement | while_statement | for_statement
assignment       ->  target ('=' | '+=' | '-=' | '*=' | '/=') test
if_statement     ->  'if' test ':' NEWLINE INDENT block DEDENT
                     ( 'elif' test ':' NEWLINE INDENT block DEDENT )*
                     ( 'else' ':' NEWLINE INDENT block DEDENT )?
while_statement  ->  'while' test ':' NEWLINE INDENT block DEDENT
for_statement    ->  'for' target 'in' test ':' NEWLINE INDENT block DEDENT
block            ->  statement+
```

Nested structures are implemented through recursion. A `block` contains statements, and a
statement can itself be an `if`, `while` or `for` with its own `block`, allowing deep nesting.

### Indentation

`src/PythonLexerBase.cpp` keeps a stack of indentation levels, checking each
new line and ensuring it has the correct indentation. A deeper line
pushes a level and produces `INDENT`, while a shallower line pops levels and produces one
`DEDENT` token for each level closed. `INDENT` and `DEDENT` essentially act as the grammar's `{` and `}`.

### Comments

```
COMMENT : '#' ~[\r\n]* -> channel(HIDDEN) ;
```

Comments, denoted with `#` in Python, must not show up in the parse tree. The above rule ensures the entire 
line from `#` becomes a `COMMENT` token on the hidden channel. It stays in the token stream and
the parser never sees it, therefore comments never appear in the parse tree.

## Demo video

https://youtu.be/rSVP4d2xXgE

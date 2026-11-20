# Parser-Project — a Python 3 parser built with ANTLR 4 (C++)

CS 4450 Parser Project. This repository contains a parser for a subset of
Python 3, written as an ANTLR 4 grammar and driven by a small C++ program that
prints the resulting **parse tree**.

Python is indentation sensitive, so the lexer does more than match regular
expressions: it tracks an indentation stack and injects `INDENT` / `DEDENT`
tokens. That machinery is already in place (see
[src/PythonLexerBase.cpp](src/PythonLexerBase.cpp)) so the later deliverables
can add block statements without reworking the lexer.

## Team members

- Derek Nissen
- Alex Lebedev
- Tanner Kuchar
- Ashton Wooster

## Project status

| Deliverable | Features | Status |
| --- | --- | --- |
| #1 | Arithmetic operators `+ - * / %`, assignment operators `= += -= *= /=` | Done |
| #2 | `if` / `elif` / `else`, conditionals `< <= > >= == != and or not` | Needs testing |
| #3 | `while` / `for` loops, nested structures, comments | Comments done; loops not started |

## Requirements

| Requirement | Version used | Notes |
| --- | --- | --- |
| C++ compiler | C++17 (AppleClang 17 / GCC 9+ / MSVC 2019+) | Any C++17 compiler works |
| CMake | 3.22 or newer | `brew install cmake`, `apt install cmake`, or cmake.org |
| Java runtime | 11 or newer | Only needed to run the ANTLR tool (a `.jar`) |
| ANTLR | 4.13.2 | Tool jar **and** C++ runtime are downloaded automatically |

Nothing else has to be installed. The first CMake configure step:

1. downloads `tools/antlr-4.13.2-complete.jar` if it is not already there, and
2. downloads and builds the ANTLR C++ runtime inside `build/`.

Both are ignored by git, so every teammate gets them on their own machine.

## Building

From the repository root:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

The first build takes a few minutes because the ANTLR C++ runtime is compiled
from source; later builds are fast. The executable is `build/pyparse`.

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
./build/pyparse tests/project_deliverable_1.py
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
|   |       `-- expression
...
OK: 'tests/project_deliverable_1.py' parsed with no errors.
```

Seeing an error reported:

```sh
./build/pyparse tests/errors/bad_syntax.py
```

## Running the tests

Every `.py` file directly under `tests/` must parse cleanly:

```sh
ctest --test-dir build --output-on-failure
```

`tests/errors/` holds files that are *supposed* to fail, so they are excluded
from that sweep and are run by hand.

## Repository layout

```
grammar/PythonLexer.g4     token rules + the INDENT/DEDENT declaration
grammar/PythonParser.g4    grammar rules (the CFG)
src/PythonLexerBase.cpp    indentation stack, blank-line and bracket handling
src/main.cpp               command line driver and parse-tree printer
tests/                     Python inputs that must parse
tests/errors/              Python inputs that must be rejected
tools/                     the ANTLR tool jar (downloaded, not committed)
```

## Grammar notes (Deliverable 1)

The expression rules form the classic precedence cascade

```
expression  ->  term ( ('+' | '-') term )*
term        ->  factor ( ('*' | '/' | '%') factor )*
factor      ->  '+' factor | '-' factor | atom
atom        ->  NAME | NUMBER | STRING | True | False | None | list | '(' expression ')'
```

so the **shape of the parse tree itself shows precedence**: `*`, `/` and `%`
sit deeper than `+` and `-`, and the `(op operand)*` loops make the binary
operators left associative, as in Python.

Assignment is a separate rule, which keeps assignment out of expressions
exactly as Python does (`x = y = 1` is a statement, never a value):

```
statement   ->  simple_statement NEWLINE
assignment  ->  target ('=' | '+=' | '-=' | '*=' | '/=') expression
target      ->  NAME
```

## Demo video

_(link to be added)_

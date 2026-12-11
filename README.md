# Parser-Project — a Python 3 parser built with ANTLR 4 (C++)

CS 4450 Parser Project. This repository contains a parser for a subset of
Python 3, written as an ANTLR 4 grammar and driven by a small C++ program that
prints the resulting **parse tree**.

## The parser currently supports

- **Deliverable 1:** arithmetic `+ - * / %`, assignment `= += -= *= /=`
- **Deliverable 2:** `if` / `elif` / `else`, comparisons `< <= > >= == !=`, `and` / `or` / `not`
- **Deliverable 3:** `while` and `for` loops, nested structures, `#` comments

Python is indentation sensitive, so the lexer does more than match regular
expressions: it tracks an indentation stack and injects `INDENT` / `DEDENT`
tokens. 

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
2. downloads and builds the ANTLR C++ runtime inside `build/`.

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

## How the grammar works

### Expressions and order of operations (Deliverables 1 & 2)

Each rule is one level of precedence. Rules lower in the list bind tighter, so
they sit deeper in the parse tree and are grouped first:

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

So the shape of the parse tree shows precedence, and the
`( op operand )*` loops make binary operators left associative, as in Python.

### Statements (Deliverables 1–3)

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

**Nested structures** come from recursion: a `block` contains statements, and a
statement can itself be an `if`, `while` or `for` with its own `block`.

### Indentation

`src/PythonLexerBase.cpp` keeps a stack of indentation levels. A deeper line
pushes a level and emits `INDENT`; a shallower line pops levels and emits one
`DEDENT` per level closed. `INDENT` and `DEDENT` act as the grammar's `{` and `}`.

### Comments

```
COMMENT : '#' ~[\r\n]* -> channel(HIDDEN) ;
```

Everything from `#` to the end of the line becomes a `COMMENT` token on the
**hidden channel**. It stays in the token stream (visible with `--tokens`), but
the parser never sees it, so comments never appear in the parse tree. Lines that
contain only a comment are also ignored by the indentation tracker, so a comment
at any indentation cannot break a block.

## Demo video

https://youtu.be/rSVP4d2xXgE
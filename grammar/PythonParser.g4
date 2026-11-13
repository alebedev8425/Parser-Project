// Grammar rules for our Python 3.x subset. CS 4450 Parser Project, Deliverable 1.
parser grammar PythonParser;

options { tokenVocab = PythonLexer; }

// A source file is a sequence of logical lines; blank lines never reach us
file_input
    : ( NEWLINE | statement )* EOF
    ;

statement
    : simple_statement NEWLINE
    ;

simple_statement
    : assignment
    | expression          // a bare expression on its own line
    ;

// target = expr  /  target += expr  /  ...
assignment
    : target assign_op expression
    ;

assign_op
    : ASSIGN              # simpleAssign
    | ADD_ASSIGN          # addAssign
    | SUB_ASSIGN          # subAssign
    | MUL_ASSIGN          # mulAssign
    | DIV_ASSIGN          # divAssign
    ;

// Its own rule so subscripts (a[0] = ...) can be added in a later deliverable
target
    : NAME
    ;

// Lowest precedence: addition and subtraction, left associative
expression
    : term ( add_op term )*
    ;

add_op
    : PLUS
    | MINUS
    ;

// Higher precedence: multiplication, division and modulo, left associative
term
    : factor ( mul_op factor )*
    ;

mul_op
    : STAR
    | SLASH
    | PERCENT
    ;

// Highest precedence: unary sign, which may be stacked (- -x)
factor
    : PLUS  factor        # unaryPlus
    | MINUS factor        # unaryMinus
    | atom                # atomExpr
    ;

atom
    : NAME                        # variable
    | NUMBER                      # number
    | STRING                      # string
    | TRUE                        # trueLiteral
    | FALSE                       # falseLiteral
    | NONE                        # noneLiteral
    | list_literal                # listValue
    | LPAREN expression RPAREN    # parenthesized
    ;

// [1, 2, 3] -- a trailing comma is legal Python, so allow it
list_literal
    : LBRACK ( expression ( COMMA expression )* COMMA? )? RBRACK
    ;

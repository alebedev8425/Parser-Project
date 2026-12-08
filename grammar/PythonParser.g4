// Grammar rules for our Python 3.x subset. CS 4450 Parser Project, Deliverable 1.
parser grammar PythonParser;

options { tokenVocab = PythonLexer; }

// A source file is a sequence of logical lines; blank lines never reach us
file_input
    : ( NEWLINE | statement )* EOF
    ;

statement
    : simple_statement NEWLINE
    | if_statement
    | while_statement
    | for_statement
    ;

while_statement
    : WHILE test COLON NEWLINE INDENT block DEDENT
    ;

for_statement
    : FOR target IN test COLON NEWLINE INDENT block DEDENT
    ;

simple_statement
    : assignment
    | test          // a bare expression on its own line
    ;

// target = expr  /  target += expr  /  ...
assignment
    : target assign_op test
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

// Deliverable 2: if-elif-else
if_statement
    : IF test COLON NEWLINE INDENT block DEDENT ( ELIF test COLON NEWLINE INDENT block DEDENT )* ( ELSE COLON NEWLINE INDENT block DEDENT )?
    ;

block
    : statement+
    ;

test
    : or_test
    ;

or_test
    : and_test ( OR and_test )*
    ;

and_test
    : not_test ( AND not_test )*
    ;

not_test
    : NOT not_test
    | comparison
    ;

// Can chain expressions
comparison
    : expression ( comparison_op expression )*
    ;

comparison_op
    : LESS_EQUAL
    | GREATER_EQUAL
    | EQUAL
    | NOT_EQUAL
    | LESS
    | GREATER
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
    | call                        # callValue
    | NUMBER                      # number
    | STRING                      # string
    | TRUE                        # trueLiteral
    | FALSE                       # falseLiteral
    | NONE                        # noneLiteral
    | list_literal                # listValue
    | LPAREN test RPAREN    # parenthesized
    ;

call
    : NAME LPAREN ( test ( COMMA test )* COMMA? )? RPAREN
    ;

// [1, 2, 3] -- a trailing comma is legal Python, so allow it
list_literal
    : LBRACK ( test ( COMMA test )* COMMA? )? RBRACK
    ;

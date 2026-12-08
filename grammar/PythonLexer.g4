// Token rules for our Python 3.x subset. CS 4450 Parser Project.
lexer grammar PythonLexer;

options { superClass = PythonLexerBase; }

@header {
#include "PythonLexerBase.h"
}

// Synthetic tokens: no rule matches these, PythonLexerBase creates them.
tokens { INDENT, DEDENT }

// Keywords
TRUE  : 'True'  ;
FALSE : 'False' ;
NONE  : 'None'  ;

IF : 'if' ;
ELIF : 'elif' ;
ELSE : 'else' ;
AND : 'and' ;
OR : 'or' ;
NOT : 'not' ;

// Comparison Operators with longest forms first
LESS_EQUAL : '<=' ;
GREATER_EQUAL : '>=' ;
EQUAL : '==' ;
NOT_EQUAL : '!=' ;
LESS : '<' ;
GREATER : '>' ;

// Assignment operators, listed first so maximal munch picks '+=' over '+' then '='
ADD_ASSIGN : '+=' ;
SUB_ASSIGN : '-=' ;
MUL_ASSIGN : '*=' ;
DIV_ASSIGN : '/=' ;
ASSIGN     : '='  ;

// Arithmetic operators
PLUS    : '+' ;
MINUS   : '-' ;
STAR    : '*' ;
SLASH   : '/' ;
PERCENT : '%' ;

// Delimiters
LPAREN : '(' ;
RPAREN : ')' ;
LBRACK : '[' ;
RBRACK : ']' ;
LBRACE : '{' ;
RBRACE : '}' ;
COMMA  : ',' ;
COLON  : ':' ;

// While / For / Nested Structure support
WHILE : 'while' ;
FOR   : 'for' ;
IN    : 'in' ;

// Identifiers and literals
NAME : [a-zA-Z_] [a-zA-Z_0-9]* ;

NUMBER : FLOAT_LIT | INT_LIT ;

fragment INT_LIT   : DIGIT+ ;
fragment FLOAT_LIT : DIGIT+ '.' DIGIT* EXPONENT?
                   | '.' DIGIT+ EXPONENT?
                   | DIGIT+ EXPONENT
                   ;
fragment EXPONENT  : [eE] [+-]? DIGIT+ ;
fragment DIGIT     : [0-9] ;

STRING : '"'  ( ESC | ~["\\\r\n] )* '"'
       | '\'' ( ESC | ~['\\\r\n] )* '\''
       ;

fragment ESC : '\\' . ;

// Deliberately greedy on [ \t]*: the token text carries the next line's
// indentation, which PythonLexerBase measures to emit INDENT / DEDENT.
NEWLINE : ( '\r\n' | '\n' | '\r' ) [ \t]* ;

// Explicit line joining: a trailing backslash glues two physical lines into one
LINE_JOIN : '\\' ( '\r\n' | '\n' | '\r' ) -> skip ;

// Comments stay in the stream but on the hidden channel, so the parser skips them
COMMENT : '#' ~[\r\n]* -> channel(HIDDEN) ;

// Whitespace inside a line; indentation is consumed by NEWLINE above
WS : [ \t\f]+ -> channel(HIDDEN) ;

// Fallback so an illegal character is reported instead of silently warned about
ERROR_CHAR : . ;

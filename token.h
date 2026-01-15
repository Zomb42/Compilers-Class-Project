#ifndef TOKEN_H
#define TOKEN_H
#include <stdio.h>

/**/
typedef enum {
    TOKEN_ARRAY = 258,
    TOKEN_AUTO = 259,
    TOKEN_BOOLEAN = 260,
    TOKEN_CARRAY = 261,
    TOKEN_CHAR = 262,
    TOKEN_ELSE = 263,
    TOKEN_FALSE = 264,
    TOKEN_FLOAT = 265,
    TOKEN_DOUBLE = 266,
    TOKEN_FOR = 267,
    TOKEN_FUNCTION = 268,
    TOKEN_IF = 269,
    TOKEN_INTEGER = 270,
    TOKEN_PRINT = 271,
    TOKEN_RETURN = 272,
    TOKEN_STRING = 273,
    TOKEN_TRUE = 274,
    TOKEN_VOID = 275,
    TOKEN_WHILE = 276,
    TOKEN_LPAREN = 277,
    TOKEN_RPAREN = 278,
    TOKEN_LBRACKET = 279,
    TOKEN_RBRACKET = 280,
    TOKEN_LBRACE = 281,
    TOKEN_RBRACE = 282,
    TOKEN_SEMICOLON = 283,
    TOKEN_COMMA = 284,
    TOKEN_COLON = 285,
    TOKEN_INCREMENT = 286,
    TOKEN_DECREMENT = 287,
    TOKEN_PLUS = 288,
    TOKEN_MINUS = 289,
    TOKEN_MULTIPLY = 290,
    TOKEN_DIVIDE = 291,
    TOKEN_MODULO = 292,
    TOKEN_EXPONENT = 293,
    TOKEN_HASH = 294,
    TOKEN_LE = 295,
    TOKEN_GE = 296,
    TOKEN_LT = 297,
    TOKEN_GT = 298,
    TOKEN_EQ = 299,
    TOKEN_NE = 300,
    TOKEN_AND = 301,
    TOKEN_OR = 302,
    TOKEN_NOT = 303,
    TOKEN_ASSIGN = 304,
    TOKEN_INTEGER_LITERAL = 305,
    TOKEN_DOUBLE_LITERAL = 306,
    TOKEN_STRING_LITERAL = 307,
    TOKEN_CHAR_LITERAL = 308,
    TOKEN_IDENTIFIER = 309,
    TOKEN_EOF = 0
} token_t;



// Function declarations
char* token_string(token_t token);
long long convert_integer_literal(const char* text);
int process_char_literal(const char* text, char* output);
int process_string_literal(const char* text, char* output);

// Flex variables
extern char* yytext;
extern int yylex();
extern FILE* yyin;
extern int line_number;

#endif
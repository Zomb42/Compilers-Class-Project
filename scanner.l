%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "token.h"
#include "encoder.h"

// Need to declare yylval for Bison


typedef union {
    struct decl *decl;
    struct stmt *stmt;
    struct expr *expr;
    struct type *type;
    struct param_list *param_list;
    char *name;
} YYSTYPE;

extern YYSTYPE yylval;

int line_number = 1;
%}

%option noyywrap

%%


[ \t\r]+        { /* ignore whitespace */ }
\n              { line_number++; }

\/\*([^*]|\*+[^*/])*\*+\/  { 
    char *p = yytext;
    while (*p) {
        if (*p == '\n') line_number++;
        p++;
    }
}

\/\*  { 
    fprintf(stderr, "scan error: unterminated comment\n");
    exit(1);
}
\/\/[^\n]*      { /* ignore single line comments */ }

"array"         { return TOKEN_ARRAY; }
"auto"          { return TOKEN_AUTO; }
"boolean"       { return TOKEN_BOOLEAN; }
"carray"        { return TOKEN_CARRAY; }
"char"          { return TOKEN_CHAR; }
"else"          { return TOKEN_ELSE; }
"false"         { return TOKEN_FALSE; }
"float"         { return TOKEN_FLOAT; }
"double"        { return TOKEN_DOUBLE; }
"for"           { return TOKEN_FOR; }
"function"      { return TOKEN_FUNCTION; }
"if"            { return TOKEN_IF; }
"integer"       { return TOKEN_INTEGER; }
"print"         { return TOKEN_PRINT; }
"return"        { return TOKEN_RETURN; }
"string"        { return TOKEN_STRING; }
"true"          { return TOKEN_TRUE; }
"void"          { return TOKEN_VOID; }
"while"         { return TOKEN_WHILE; }

"("             { return TOKEN_LPAREN; }
")"             { return TOKEN_RPAREN; }
"["             { return TOKEN_LBRACKET; }
"]"             { return TOKEN_RBRACKET; }
"{"             { return TOKEN_LBRACE; }
"}"             { return TOKEN_RBRACE; }
";"             { return TOKEN_SEMICOLON; }
","             { return TOKEN_COMMA; }
":"             { return TOKEN_COLON; }

"++"            { return TOKEN_INCREMENT; }
"--"            { return TOKEN_DECREMENT; }
"+"             { return TOKEN_PLUS; }
"-"             { return TOKEN_MINUS; }
"*"             { return TOKEN_MULTIPLY; }
"/"             { return TOKEN_DIVIDE; }
"%"             { return TOKEN_MODULO; }
"^"             { return TOKEN_EXPONENT; }
"#"             { return TOKEN_HASH; }

"<="            { return TOKEN_LE; }
">="            { return TOKEN_GE; }
"<"             { return TOKEN_LT; }
">"             { return TOKEN_GT; }
"=="            { return TOKEN_EQ; }
"!="            { return TOKEN_NE; }
"&&"            { return TOKEN_AND; }
"||"            { return TOKEN_OR; }
"!"             { return TOKEN_NOT; }
"="             { return TOKEN_ASSIGN; }

0x[0-9A-Fa-f]+ { 
    yylval.name = strdup(yytext);
    return TOKEN_INTEGER_LITERAL; 
}
0b[01]+         { 
    yylval.name = strdup(yytext);
    return TOKEN_INTEGER_LITERAL; 
}
[0-9]+\.[0-9]+[eE][+-]?[0-9]+  { 
    yylval.name = strdup(yytext);
    return TOKEN_DOUBLE_LITERAL; 
}
[0-9]+[eE][+-]?[0-9]+          { 
    yylval.name = strdup(yytext);
    return TOKEN_DOUBLE_LITERAL; 
}
[0-9]+\.[0-9]+  { 
    yylval.name = strdup(yytext);
    return TOKEN_DOUBLE_LITERAL; 
}
[0-9]+          { 
    yylval.name = strdup(yytext);
    return TOKEN_INTEGER_LITERAL; 
}

[0-9]+[A-Za-z]+  { 
    fprintf(stderr, "scan error: invalid number format\n");
    exit(1);
}

[0-9][a-zA-Z_][a-zA-Z0-9_]*  { 
    fprintf(stderr, "scan error: identifier cannot start with digit\n");
    exit(1);
}

\"(\\0x[0-9A-Fa-f]{2}|\\.|[^\"\\\n])*\"  { 
    yylval.name = strdup(yytext);
    return TOKEN_STRING_LITERAL; 
}

'(\\0x[0-9A-Fa-f]{2}|\\.|[^'\\\n])'      { 
    yylval.name = strdup(yytext);
    return TOKEN_CHAR_LITERAL; 
}

[a-zA-Z_][a-zA-Z0-9_]*  { 
    if (strlen(yytext) > 255) {
        fprintf(stderr, "scan error: identifier exceeds 255 characters\n");
        exit(1);
    }
    yylval.name = strdup(yytext);
    return TOKEN_IDENTIFIER; 
}

.               { 
    fprintf(stderr, "scan error: %c is not a valid character\n", yytext[0]);
    exit(1);
}

%%

/* Helper functions */
char* token_string(token_t token) {
    switch(token) {
        case TOKEN_ARRAY: return "TOKEN_ARRAY";
        case TOKEN_AUTO: return "TOKEN_AUTO";
        case TOKEN_BOOLEAN: return "TOKEN_BOOLEAN";
        case TOKEN_CARRAY: return "TOKEN_CARRAY";
        case TOKEN_CHAR: return "TOKEN_CHAR";
        case TOKEN_ELSE: return "TOKEN_ELSE";
        case TOKEN_FALSE: return "TOKEN_FALSE";
        case TOKEN_FLOAT: return "TOKEN_FLOAT";
        case TOKEN_DOUBLE: return "TOKEN_DOUBLE";
        case TOKEN_FOR: return "TOKEN_FOR";
        case TOKEN_FUNCTION: return "TOKEN_FUNCTION";
        case TOKEN_IF: return "TOKEN_IF";
        case TOKEN_INTEGER: return "TOKEN_INTEGER";
        case TOKEN_PRINT: return "TOKEN_PRINT";
        case TOKEN_RETURN: return "TOKEN_RETURN";
        case TOKEN_STRING: return "TOKEN_STRING";
        case TOKEN_TRUE: return "TOKEN_TRUE";
        case TOKEN_VOID: return "TOKEN_VOID";
        case TOKEN_WHILE: return "TOKEN_WHILE";
        case TOKEN_LPAREN: return "TOKEN_LPAREN";
        case TOKEN_RPAREN: return "TOKEN_RPAREN";
        case TOKEN_LBRACKET: return "TOKEN_LBRACKET";
        case TOKEN_RBRACKET: return "TOKEN_RBRACKET";
        case TOKEN_LBRACE: return "TOKEN_LBRACE";
        case TOKEN_RBRACE: return "TOKEN_RBRACE";
        case TOKEN_SEMICOLON: return "TOKEN_SEMICOLON";
        case TOKEN_COMMA: return "TOKEN_COMMA";
        case TOKEN_COLON: return "TOKEN_COLON";
        case TOKEN_INCREMENT: return "TOKEN_INCREMENT";
        case TOKEN_DECREMENT: return "TOKEN_DECREMENT";
        case TOKEN_PLUS: return "TOKEN_PLUS";
        case TOKEN_MINUS: return "TOKEN_MINUS";
        case TOKEN_MULTIPLY: return "TOKEN_MULTIPLY";
        case TOKEN_DIVIDE: return "TOKEN_DIVIDE";
        case TOKEN_MODULO: return "TOKEN_MODULO";
        case TOKEN_EXPONENT: return "TOKEN_EXPONENT";
        case TOKEN_HASH: return "TOKEN_HASH";
        case TOKEN_LE: return "TOKEN_LE";
        case TOKEN_GE: return "TOKEN_GE";
        case TOKEN_LT: return "TOKEN_LT";
        case TOKEN_GT: return "TOKEN_GT";
        case TOKEN_EQ: return "TOKEN_EQ";
        case TOKEN_NE: return "TOKEN_NE";
        case TOKEN_AND: return "TOKEN_AND";
        case TOKEN_OR: return "TOKEN_OR";
        case TOKEN_NOT: return "TOKEN_NOT";
        case TOKEN_ASSIGN: return "TOKEN_ASSIGN";
        case TOKEN_INTEGER_LITERAL: return "TOKEN_INTEGER_LITERAL";
        case TOKEN_DOUBLE_LITERAL: return "TOKEN_DOUBLE_LITERAL";
        case TOKEN_STRING_LITERAL: return "TOKEN_STRING_LITERAL";
        case TOKEN_CHAR_LITERAL: return "TOKEN_CHAR_LITERAL";
        case TOKEN_IDENTIFIER: return "TOKEN_IDENTIFIER";
        case TOKEN_EOF: return "TOKEN_EOF";
        default: return "TOKEN_UNKNOWN";
    }
}

/* Convert integer literal to decimal value */
long long convert_integer_literal(const char* text) {
    if (text[0] == '0' && text[1] == 'x') {
        // Hexadecimal
        return strtoll(text, NULL, 16);
    } else if (text[0] == '0' && text[1] == 'b') {
        // Binary
        return strtoll(text + 2, NULL, 2);
    } else {
        // Decimal
        return strtoll(text, NULL, 10);
    }
}

/* Process character literal */
int process_char_literal(const char* text, char* output) {
    if (strlen(text) < 3) return 0; // Must have at least 3 chars: 'x'
    
    // Remove quotes and decode
    int text_len = strlen(text);
    if (text_len - 2 > 250) return 0; // Safety check
    
    char temp[256];
    strncpy(temp, text + 1, text_len - 2);
    temp[text_len - 2] = '\0';
    
    // Add quotes back for string_decode function
    char quoted[512];
    snprintf(quoted, sizeof(quoted), "\"%s\"", temp);
    
    return string_decode(quoted, output);
}

/* Process string literal */
int process_string_literal(const char* text, char* output) {
    return string_decode(text, output);
}
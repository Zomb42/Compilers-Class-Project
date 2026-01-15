%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define YYTOKENTYPE

#include "token.h"
#include "decl.h"
#include "stmt.h"
#include "expr.h"
#include "type.h"
#include "param_list.h"

extern int yylex();
extern char* yytext;
extern int line_number;
extern FILE* yyin;

void yyerror(const char* s);

struct decl *parser_result = 0;
%}

%union {
    struct decl *decl;
    struct stmt *stmt;
    struct expr *expr;
    struct type *type;
    struct param_list *param_list;
    char *name;
}

%token TOKEN_ARRAY
%token TOKEN_AUTO
%token TOKEN_BOOLEAN
%token TOKEN_CARRAY
%token TOKEN_CHAR
%token TOKEN_ELSE
%token TOKEN_FALSE
%token TOKEN_FLOAT
%token TOKEN_DOUBLE
%token TOKEN_FOR
%token TOKEN_FUNCTION
%token TOKEN_IF
%token TOKEN_INTEGER
%token TOKEN_PRINT
%token TOKEN_RETURN
%token TOKEN_STRING
%token TOKEN_TRUE
%token TOKEN_VOID
%token TOKEN_WHILE
%token TOKEN_LPAREN
%token TOKEN_RPAREN
%token TOKEN_LBRACKET
%token TOKEN_RBRACKET
%token TOKEN_LBRACE
%token TOKEN_RBRACE
%token TOKEN_SEMICOLON
%token TOKEN_COMMA
%token TOKEN_COLON
%token TOKEN_INCREMENT
%token TOKEN_DECREMENT
%token TOKEN_PLUS
%token TOKEN_MINUS
%token TOKEN_MULTIPLY
%token TOKEN_DIVIDE
%token TOKEN_MODULO
%token TOKEN_EXPONENT
%token TOKEN_HASH
%token TOKEN_LE
%token TOKEN_GE
%token TOKEN_LT
%token TOKEN_GT
%token TOKEN_EQ
%token TOKEN_NE
%token TOKEN_AND
%token TOKEN_OR
%token TOKEN_NOT
%token TOKEN_ASSIGN

/* Tokens that carry string values */
%token <name> TOKEN_INTEGER_LITERAL
%token <name> TOKEN_DOUBLE_LITERAL
%token <name> TOKEN_STRING_LITERAL
%token <name> TOKEN_CHAR_LITERAL
%token <name> TOKEN_IDENTIFIER

%type <decl> program decl_list decl
%type <stmt> stmt stmt_list matched_stmt unmatched_stmt
%type <expr> expr expr_list expr_or expr_and expr_compare expr_add expr_mul expr_exp expr_unary expr_postfix expr_primary expr_or_empty
%type <type> type function_type
%type <param_list> param_list param
%type <name> name

%start program

%%

program: decl_list
       { parser_result = $1; }
       | /* empty program */
       { parser_result = 0; }
       ;

decl_list: decl_list decl
         { 
             if($1) {
                 struct decl *d = $1;
                 while(d->next) d = d->next;
                 d->next = $2;
                 $$ = $1;
             } else {
                 $$ = $2;
             }
         }
         | decl
         { $$ = $1; }
         ;

decl: name TOKEN_COLON type TOKEN_SEMICOLON
    { $$ = decl_create($1, $3, 0, 0, 0); }
    | name TOKEN_COLON type TOKEN_ASSIGN expr TOKEN_SEMICOLON
    { $$ = decl_create($1, $3, $5, 0, 0); }
    | name TOKEN_COLON type TOKEN_ASSIGN TOKEN_LBRACE expr_list TOKEN_RBRACE TOKEN_SEMICOLON
    { $$ = decl_create($1, $3, $6, 0, 0); }
    | name TOKEN_COLON function_type TOKEN_ASSIGN TOKEN_LBRACE stmt_list TOKEN_RBRACE
    { $$ = decl_create($1, $3, 0, $6, 0); }
    | name TOKEN_COLON function_type TOKEN_SEMICOLON
    { $$ = decl_create($1, $3, 0, 0, 0); }
    ;

name: TOKEN_IDENTIFIER
    { 
        $$ = $1;  /* Value already stored by scanner in yylval */
    }
    ;

type: TOKEN_INTEGER
    { $$ = type_create(TYPE_INTEGER, 0, 0); }
    | TOKEN_STRING
    { $$ = type_create(TYPE_STRING, 0, 0); }
    | TOKEN_BOOLEAN
    { $$ = type_create(TYPE_BOOLEAN, 0, 0); }
    | TOKEN_CHAR
    { $$ = type_create(TYPE_CHARACTER, 0, 0); }
    | TOKEN_VOID
    { $$ = type_create(TYPE_VOID, 0, 0); }
    | TOKEN_FLOAT
    { $$ = type_create(TYPE_FLOAT, 0, 0); }
    | TOKEN_DOUBLE
    { $$ = type_create(TYPE_DOUBLE, 0, 0); }
    | TOKEN_AUTO
    { $$ = type_create(TYPE_AUTO, 0, 0); }
    | TOKEN_ARRAY TOKEN_LBRACKET expr TOKEN_RBRACKET type
    { 
        $$ = type_create(TYPE_ARRAY, $5, 0);
        $$->size = $3;
    }
    | TOKEN_ARRAY TOKEN_LBRACKET TOKEN_RBRACKET type
    { $$ = type_create(TYPE_ARRAY, $4, 0); }
    | TOKEN_CARRAY TOKEN_LBRACKET expr TOKEN_RBRACKET type
    { 
        $$ = type_create(TYPE_CARRAY, $5, 0);
        $$->size = $3;
    }
    | TOKEN_CARRAY TOKEN_LBRACKET TOKEN_RBRACKET type
    { 
        $$ = type_create(TYPE_CARRAY, $4, 0); 
    }
    ;

function_type: TOKEN_FUNCTION type TOKEN_LPAREN param_list TOKEN_RPAREN
             { $$ = type_create(TYPE_FUNCTION, $2, $4); }
             | TOKEN_FUNCTION type TOKEN_LPAREN TOKEN_RPAREN
             { $$ = type_create(TYPE_FUNCTION, $2, 0); }
             ;

param_list: param_list TOKEN_COMMA param
          { 
              struct param_list *p = $1;
              while(p->next) p = p->next;
              p->next = $3;
              $$ = $1;
          }
          | param
          { $$ = $1; }
          ;

param: name TOKEN_COLON type
     { $$ = param_list_create($1, $3, 0); }
     ;

stmt_list: stmt_list stmt
         { 
             if($1) {
                 struct stmt *s = $1;
                 while(s->next) s = s->next;
                 s->next = $2;
                 $$ = $1;
             } else {
                 $$ = $2;
             }
         }
         | /* empty */
         { $$ = 0; }
         ;

stmt: matched_stmt
    { $$ = $1; }
    | unmatched_stmt
    { $$ = $1; }
    ;

matched_stmt: decl
            { $$ = stmt_create(STMT_DECL, $1, 0, 0, 0, 0, 0, 0); }
            | expr TOKEN_SEMICOLON
            { $$ = stmt_create(STMT_EXPR, 0, 0, $1, 0, 0, 0, 0); }
            | TOKEN_SEMICOLON
            { $$ = 0; }
            | TOKEN_IF TOKEN_LPAREN expr TOKEN_RPAREN matched_stmt TOKEN_ELSE matched_stmt
            { $$ = stmt_create(STMT_IF_ELSE, 0, 0, $3, 0, $5, $7, 0); }
            | TOKEN_FOR TOKEN_LPAREN expr_or_empty TOKEN_SEMICOLON expr_or_empty TOKEN_SEMICOLON expr_or_empty TOKEN_RPAREN matched_stmt
            { $$ = stmt_create(STMT_FOR, 0, $3, $5, $7, $9, 0, 0); }
            | TOKEN_PRINT TOKEN_SEMICOLON
            { $$ = stmt_create(STMT_PRINT, 0, 0, 0, 0, 0, 0, 0); }
            | TOKEN_PRINT expr_list TOKEN_SEMICOLON
            { $$ = stmt_create(STMT_PRINT, 0, 0, $2, 0, 0, 0, 0); }
            | TOKEN_RETURN expr TOKEN_SEMICOLON
            { $$ = stmt_create(STMT_RETURN, 0, 0, $2, 0, 0, 0, 0); }
            | TOKEN_RETURN TOKEN_SEMICOLON
            { $$ = stmt_create(STMT_RETURN, 0, 0, 0, 0, 0, 0, 0); }
            | TOKEN_LBRACE stmt_list TOKEN_RBRACE
            { $$ = stmt_create(STMT_BLOCK, 0, 0, 0, 0, $2, 0, 0); }
            | TOKEN_WHILE TOKEN_LPAREN expr TOKEN_RPAREN matched_stmt
            { $$ = stmt_create(STMT_WHILE, 0, 0, $3, 0, $5, 0, 0); }
            ;

unmatched_stmt: TOKEN_IF TOKEN_LPAREN expr TOKEN_RPAREN stmt
              { $$ = stmt_create(STMT_IF_ELSE, 0, 0, $3, 0, $5, 0, 0); }
              | TOKEN_IF TOKEN_LPAREN expr TOKEN_RPAREN matched_stmt TOKEN_ELSE unmatched_stmt
              { $$ = stmt_create(STMT_IF_ELSE, 0, 0, $3, 0, $5, $7, 0); }
              | TOKEN_FOR TOKEN_LPAREN expr_or_empty TOKEN_SEMICOLON expr_or_empty TOKEN_SEMICOLON expr_or_empty TOKEN_RPAREN unmatched_stmt
              { $$ = stmt_create(STMT_FOR, 0, $3, $5, $7, $9, 0, 0); }
              | TOKEN_WHILE TOKEN_LPAREN expr TOKEN_RPAREN unmatched_stmt
              { $$ = stmt_create(STMT_WHILE, 0, 0, $3, 0, $5, 0, 0); }
              ;

expr_or_empty: expr
             { $$ = $1; }
             | /* empty */
             { $$ = 0; }
             ;

expr_list: expr TOKEN_COMMA expr_list
         { $$ = expr_create(EXPR_ARG, $1, $3); }
         | expr
         { $$ = $1; }
         ;

expr: expr_or TOKEN_ASSIGN expr
    { $$ = expr_create(EXPR_ASSIGN, $1, $3); }
    | expr_or
    { $$ = $1; }
    ;

expr_or: expr_or TOKEN_OR expr_and
       { $$ = expr_create(EXPR_OR, $1, $3); }
       | expr_and
       { $$ = $1; }
       ;

expr_and: expr_and TOKEN_AND expr_compare
        { $$ = expr_create(EXPR_AND, $1, $3); }
        | expr_compare
        { $$ = $1; }
        ;

expr_compare: expr_compare TOKEN_LT expr_add
            { $$ = expr_create(EXPR_LT, $1, $3); }
            | expr_compare TOKEN_GT expr_add
            { $$ = expr_create(EXPR_GT, $1, $3); }
            | expr_compare TOKEN_LE expr_add
            { $$ = expr_create(EXPR_LE, $1, $3); }
            | expr_compare TOKEN_GE expr_add
            { $$ = expr_create(EXPR_GE, $1, $3); }
            | expr_compare TOKEN_EQ expr_add
            { $$ = expr_create(EXPR_EQ, $1, $3); }
            | expr_compare TOKEN_NE expr_add
            { $$ = expr_create(EXPR_NE, $1, $3); }
            | expr_add
            { $$ = $1; }
            ;

expr_add: expr_add TOKEN_PLUS expr_mul
        { $$ = expr_create(EXPR_ADD, $1, $3); }
        | expr_add TOKEN_MINUS expr_mul
        { $$ = expr_create(EXPR_SUB, $1, $3); }
        | expr_mul
        { $$ = $1; }
        ;

expr_mul: expr_mul TOKEN_MULTIPLY expr_exp
        { $$ = expr_create(EXPR_MUL, $1, $3); }
        | expr_mul TOKEN_DIVIDE expr_exp
        { $$ = expr_create(EXPR_DIV, $1, $3); }
        | expr_mul TOKEN_MODULO expr_exp
        { $$ = expr_create(EXPR_MOD, $1, $3); }
        | expr_exp
        { $$ = $1; }
        ;

expr_exp: expr_unary TOKEN_EXPONENT expr_exp
        { $$ = expr_create(EXPR_EXP, $1, $3); }
        | expr_unary
        { $$ = $1; }
        ;

expr_unary: TOKEN_MINUS expr_unary
          { $$ = expr_create(EXPR_NEG, 0, $2); }
          | TOKEN_NOT expr_unary
          { $$ = expr_create(EXPR_NOT, 0, $2); }
          | TOKEN_HASH expr_unary
          { $$ = expr_create(EXPR_HASH, 0, $2); }
          | expr_postfix
          { $$ = $1; }
          ;

expr_postfix: expr_postfix TOKEN_INCREMENT
            { $$ = expr_create(EXPR_INCREMENT, $1, 0); }
            | expr_postfix TOKEN_DECREMENT
            { $$ = expr_create(EXPR_DECREMENT, $1, 0); }
            | expr_postfix TOKEN_LBRACKET expr TOKEN_RBRACKET
            { $$ = expr_create(EXPR_SUBSCRIPT, $1, $3); }
            | expr_postfix TOKEN_LPAREN expr_list TOKEN_RPAREN
            { $$ = expr_create(EXPR_CALL, $1, $3); }
            | expr_postfix TOKEN_LPAREN TOKEN_RPAREN
            { $$ = expr_create(EXPR_CALL, $1, 0); }
            | expr_primary
            { $$ = $1; }
            ;

expr_primary: TOKEN_INTEGER_LITERAL
            { $$ = expr_create_integer_literal(atoi($1)); }
            | TOKEN_DOUBLE_LITERAL
            { $$ = expr_create_double_literal($1); }
            | TOKEN_STRING_LITERAL
            { $$ = expr_create_string_literal($1); }
            | TOKEN_CHAR_LITERAL
            { $$ = expr_create_char_literal($1); }
            | TOKEN_TRUE
            { $$ = expr_create_boolean_literal(1); }
            | TOKEN_FALSE
            { $$ = expr_create_boolean_literal(0); }
            | TOKEN_IDENTIFIER
            { $$ = expr_create_name($1); }
            | TOKEN_LPAREN expr TOKEN_RPAREN
            { $$ = $2; }
            ;

%%

void yyerror(const char* s) {
    fprintf(stderr, "parse error: %s\n", s);
}
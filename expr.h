#ifndef EXPR_H
#define EXPR_H

#include "symbol.h"

typedef enum {
	EXPR_ADD,
	EXPR_SUB,
	EXPR_MUL,
	EXPR_DIV,
	EXPR_MOD,
	EXPR_EXP,
	EXPR_ASSIGN,
	EXPR_EQ,
	EXPR_NE,
	EXPR_LT,
	EXPR_LE,
	EXPR_GT,
	EXPR_GE,
	EXPR_AND,
	EXPR_OR,
	EXPR_NOT,
	EXPR_NEG,
	EXPR_HASH,
	EXPR_INCREMENT,
	EXPR_DECREMENT,
	EXPR_SUBSCRIPT,
	EXPR_CALL,
	EXPR_ARG,
	EXPR_NAME,
	EXPR_INTEGER_LITERAL,
	EXPR_DOUBLE_LITERAL,
	EXPR_STRING_LITERAL,
	EXPR_CHAR_LITERAL,
	EXPR_BOOLEAN_LITERAL,
} expr_t;

struct expr {
	expr_t kind;
	struct expr *left;
	struct expr *right;
	const char *name;
	int literal_value;
	const char *string_literal;
	struct symbol *symbol;
	int reg;           
   int string_label;
};

struct expr * expr_create( expr_t kind, struct expr *left, struct expr *right );
struct expr * expr_create_name( const char *n );
struct expr * expr_create_integer_literal( int c );
struct expr * expr_create_double_literal( const char *d );
struct expr * expr_create_boolean_literal( int c );
struct expr * expr_create_char_literal( const char *c );  // Takes string like "'a'"
struct expr * expr_create_string_literal( const char *str );

void expr_print( struct expr *e );
int expr_precedence( expr_t kind );

#endif
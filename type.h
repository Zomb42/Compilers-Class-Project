#ifndef TYPE_H
#define TYPE_H

#include "param_list.h"

typedef enum {
	TYPE_VOID,
	TYPE_BOOLEAN,
	TYPE_CHARACTER,
	TYPE_INTEGER,
	TYPE_STRING,
	TYPE_ARRAY,
	TYPE_CARRAY,
	TYPE_FUNCTION,
	TYPE_FLOAT,
	TYPE_DOUBLE,
	TYPE_AUTO
} type_t;

struct type {
	type_t kind;
	struct type *subtype;
	struct param_list *params;
	struct expr *size;  // For array size expressions
};

struct type * type_create( type_t kind, struct type *subtype, struct param_list *params );
void          type_print( struct type *t );

#endif
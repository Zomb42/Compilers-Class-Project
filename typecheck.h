#ifndef TYPECHECK_H
#define TYPECHECK_H

#include "decl.h"
#include "stmt.h"
#include "expr.h"
#include "type.h"

// Type checking functions
void decl_typecheck( struct decl *d );
void stmt_typecheck( struct stmt *s );
struct type * expr_typecheck( struct expr *e );
int type_equals( struct type *a, struct type *b );
// Helper functions for type operations
struct type * type_copy( struct type *t );
int type_equals( struct type *a, struct type *b );
void type_delete( struct type *t );

// Global error counter
extern int typecheck_error_count;

#endif
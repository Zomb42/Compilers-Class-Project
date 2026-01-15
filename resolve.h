#ifndef RESOLVE_H
#define RESOLVE_H

#include "decl.h"

void decl_resolve( struct decl *d );
void stmt_resolve( struct stmt *s );
void expr_resolve( struct expr *e );

extern int resolve_error_count;

#endif

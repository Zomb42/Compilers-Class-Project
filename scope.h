#ifndef SCOPE_H
#define SCOPE_H

#include "symbol.h"
#include "hash_table.h"

void scope_enter();
void scope_exit();

void scope_bind(const char *name, struct symbol *s);
struct symbol *scope_lookup(const char *name);
struct symbol *scope_lookup_current(const char *name);
int scope_level_get();

#endif

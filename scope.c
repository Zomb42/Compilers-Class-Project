#include "scope.h"
#include "hash_table.h"
#include "stdio.h"
#include "stdlib.h"

#define MAX_SCOPE 100 //arbitrary check to prevent bugs

static struct hash_table *scope_stack[MAX_SCOPE];
static int scope_level = 0;

void scope_enter() {
    if (scope_level >= MAX_SCOPE) {
        fprintf(stderr, "scope error: too many nested scopes\n");
        exit(1);
    }
    scope_stack[scope_level] = hash_table_create(0, 0);
    scope_level++;
}

void scope_exit() {
    if (scope_level <= 0) {
        fprintf(stderr, "scope error: cannot exit global scope\n");
        exit(1);
    }
    scope_level--;
    hash_table_delete(scope_stack[scope_level]);
}

void scope_bind(const char *name, struct symbol *s) {
    if (scope_level <= 0) {
        fprintf(stderr, "scope error: cannot bind to non-existent scope\n");
        exit(1);
    }
    hash_table_insert(scope_stack[scope_level - 1], name, s);
}

struct symbol *scope_lookup(const char *name) {
    for (int i = scope_level - 1; i >= 0; i--) {
        struct symbol *s = hash_table_lookup(scope_stack[i], name);
        if (s) return s;
    }
    return NULL;
}

struct symbol *scope_lookup_current(const char *name) {
    if (scope_level <= 0) return NULL;
    return hash_table_lookup(scope_stack[scope_level - 1], name);
}

int scope_level_get() {
    return scope_level;
}

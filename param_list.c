#include "param_list.h"
#include "scope.h"
#include "resolve.h"

#include <stdlib.h>
#include <stdio.h>

struct param_list * param_list_create(char *name, struct type *type, struct param_list *next) {
    struct param_list *p = malloc(sizeof(*p));
    p->name = name;
    p->type = type;
    p->symbol = 0;
    p->next = next;
    return p;
} 

void param_list_print(struct param_list *a) {
    if(!a) return;
    
    printf("%s: ", a->name);
    type_print(a->type);
    
    if(a->next) {
        printf(", ");
        param_list_print(a->next);
    }
}

void param_list_resolve( struct param_list *p ) {
    if (!p) return;

    p->symbol = symbol_create(SYMBOL_PARAM, p->type, p->name);
    if (scope_lookup_current(p->name)) {
        printf("resolve error: %s is already defined in this scope\n", p->name);
        resolve_error_count++;
    } else {
        scope_bind(p->name, p->symbol);
    }

    param_list_resolve(p->next);
}
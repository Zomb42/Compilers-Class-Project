#include "symbol.h"
#include <stdlib.h>
int stack_slot_counter = 0;  // Single counter for both params and locals

struct symbol * symbol_create( symbol_t kind, struct type *type, char *name ) {
    struct symbol *s = malloc(sizeof(*s));
    s->kind = kind;
    s->type = type;
    s->name = name;
    
    switch(kind) {
        case SYMBOL_GLOBAL:
            s->which = 0;
            break;
        case SYMBOL_LOCAL:
        case SYMBOL_PARAM:
            s->which = stack_slot_counter++;  // Same counter
            break;
    }
    
    return s;
}
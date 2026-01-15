#include "decl.h"
#include "type.h"
#include "stmt.h"
#include "expr.h"
#include <stdlib.h>
#include <stdio.h>

struct decl * decl_create(char *name, struct type *type, struct expr *value, struct stmt *code, struct decl *next) {
    struct decl *d = malloc(sizeof(*d));
    d->name = name;
    d->type = type;
    d->value = value;
    d->code = code;
    d->symbol = 0;
    d->next = next;
    return d;
}

void decl_print(struct decl *d, int indent) {
    if(!d) return;
    
    // Print indentation for local declarations
    for(int i = 0; i < indent; i++) {
        printf("\t");
    }
    
    printf("%s: ", d->name);
    type_print(d->type);
    
    if(d->value) {
        if(d->value->kind == EXPR_ARG) {
            // Array initializer
            printf(" = {");
            expr_print(d->value);
            printf("}");
        } else {
            printf(" = ");
            expr_print(d->value);
        }
    }
    
    if(d->code) {
        printf(" =\n");
        // Print opening brace
        for(int i = 0; i < indent; i++) {
            printf("\t");
        }
        printf("{\n");
        stmt_print(d->code, indent + 1);
        for(int i = 0; i < indent; i++) {
            printf("\t");
        }
        printf("}\n");
    } else {
        printf(";\n");
    }
    
    if(d->next) {
        printf("\n");
        decl_print(d->next, indent);
    }
}
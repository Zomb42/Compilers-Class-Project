#include "resolve.h"
#include "scope.h"
#include "symbol.h"
#include "type.h"
#include "stmt.h"
#include "expr.h"
#include "decl.h"
#include "param_list.h"
#include <stdio.h>
#include "typecheck.h"

int resolve_error_count = 0;

void decl_resolve( struct decl *d ) {
    if (!d) return;

    symbol_t kind = scope_level_get() > 1 ? SYMBOL_LOCAL : SYMBOL_GLOBAL;
    
    // Check if this name is already in the current scope
    struct symbol *existing = scope_lookup_current(d->name);
    
    if (existing) {
        if (d->type->kind == TYPE_FUNCTION && existing->type->kind == TYPE_FUNCTION) {
            // Check if types are compatible
            // Special case: allow auto return type in prototype to be refined in definition
            int types_match = 0;
            
            // Check return types
            int return_types_ok = 0;
            if (type_equals(existing->type->subtype, d->type->subtype)) {
                return_types_ok = 1;
            } else if (existing->type->subtype && existing->type->subtype->kind == TYPE_AUTO) {
                // Prototype had auto, definition can specify concrete type
                return_types_ok = 1;
            } else if (d->type->subtype && d->type->subtype->kind == TYPE_AUTO) {
                // This declaration has auto, existing had concrete type
                return_types_ok = 1;
            }
            
            // Check parameter types
            int params_match = 1;
            struct param_list *pa = existing->type->params;
            struct param_list *pb = d->type->params;
            
            while (pa && pb) {
                if (!type_equals(pa->type, pb->type)) {
                    params_match = 0;
                    break;
                }
                pa = pa->next;
                pb = pb->next;
            }
            
            // Check same number of parameters
            if (pa != NULL || pb != NULL) {
                params_match = 0;
            }
            
            types_match = return_types_ok && params_match;
            
            if (!types_match) {
                printf("resolve error: conflicting types for function %s\n", d->name);
                resolve_error_count++;
            }
            
            d->symbol = existing;
            
            // Update symbol with most complete type (definition over prototype)
            if (d->code) {
                existing->type = d->type;
            }
        } else {
            printf("resolve error: %s is already defined in this scope\n", d->name);
            resolve_error_count++;
            d->symbol = existing;
        }
    }
    else {
        // First time seeing this name - create and bind
        d->symbol = symbol_create(kind, d->type, d->name);
        scope_bind(d->name, d->symbol);
    }

    if (d->value) {
        expr_resolve(d->value);
    }

    if (d->code) {
        scope_enter();
        stack_slot_counter = 0;  // Reset counter at function start
        param_list_resolve(d->type->params);
        stmt_resolve(d->code);
        scope_exit();
    }

    decl_resolve(d->next);
}

void stmt_resolve( struct stmt *s ) {
    if (!s) return;

    switch (s->kind) {
        case STMT_DECL:
            decl_resolve(s->decl);
            break;
        case STMT_EXPR:
            expr_resolve(s->expr);
            break;
        case STMT_IF_ELSE:
            expr_resolve(s->expr);
            
            // Check that body is not a bare declaration. Specifically added post slack poll
            if (s->body && s->body->kind == STMT_DECL) {
                printf("resolve error: declaration not allowed as single statement after if\n");
                resolve_error_count++;
            }
            stmt_resolve(s->body);
            
            // Check that else body is not a bare declaration (unless it's another if)
            if (s->else_body && s->else_body->kind == STMT_DECL) {
                printf("resolve error: declaration not allowed as single statement after else\n");
                resolve_error_count++;
            }
            stmt_resolve(s->else_body);
            break;
        case STMT_FOR:
            expr_resolve(s->init_expr);  //different cases depending on type of statement
            expr_resolve(s->expr);
            expr_resolve(s->next_expr);
            
            // Check that body is not a bare declaration
            if (s->body && s->body->kind == STMT_DECL) {
                printf("resolve error: declaration not allowed as single statement in for loop\n");
                resolve_error_count++;
            }
            stmt_resolve(s->body);
            break;
        case STMT_PRINT:
            expr_resolve(s->expr);
            break;
        case STMT_RETURN:
            expr_resolve(s->expr);
            break;
        case STMT_BLOCK:
            scope_enter();
            stmt_resolve(s->body);
            scope_exit();
            break;
        case STMT_WHILE:
            expr_resolve(s->expr);
            
            // Check that body is not a bare declaration
            if (s->body && s->body->kind == STMT_DECL) {
                printf("resolve error: declaration not allowed as single statement in while loop\n");
                resolve_error_count++;
            }
            stmt_resolve(s->body);
            break;
    }

    stmt_resolve(s->next);
}

void expr_resolve( struct expr *e ) {
    if (!e) return;

    if (e->kind == EXPR_NAME) {
        e->symbol = scope_lookup(e->name);
        if (e->symbol) {
            const char *kind_str;
            switch (e->symbol->kind) {
                case SYMBOL_GLOBAL: kind_str = "global"; break;
                case SYMBOL_LOCAL:  kind_str = "local";  break; //Determines what to print
                case SYMBOL_PARAM:  kind_str = "param";  break;
            }
            
            if (e->symbol->kind == SYMBOL_GLOBAL) {
                printf("%s resolves to %s %s\n", e->name, kind_str, e->symbol->name);
            } else {
                printf("%s resolves to %s %d\n", e->name, kind_str, e->symbol->which);
            }
        } else {
            printf("resolve error: %s is not defined\n", e->name);
            resolve_error_count++;
        }
    } else {
        expr_resolve(e->left);
        expr_resolve(e->right);
    }
}
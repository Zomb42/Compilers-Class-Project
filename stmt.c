#include "stmt.h"
#include "expr.h"
#include <stdlib.h>
#include <stdio.h>

struct stmt * stmt_create(stmt_t kind, struct decl *decl, struct expr *init_expr, struct expr *expr, struct expr *next_expr, struct stmt *body, struct stmt *else_body, struct stmt *next) {
    struct stmt *s = malloc(sizeof(*s));
    s->kind = kind;
    s->decl = decl;
    s->init_expr = init_expr;
    s->expr = expr;
    s->next_expr = next_expr;
    s->body = body;
    s->else_body = else_body;
    s->next = next;
    return s;
}

static void indent_print(int indent) {
    for(int i = 0; i < indent; i++) {
        printf("\t");
    }
}

void stmt_print(struct stmt *s, int indent) {
    if(!s) return;
    
    switch(s->kind) {
        case STMT_DECL:
            decl_print(s->decl, indent);
            break;
            
        case STMT_EXPR:
            indent_print(indent);
            expr_print(s->expr);
            printf(";\n");
            break;
            
        case STMT_IF_ELSE:
            indent_print(indent);
            printf("if(");
            expr_print(s->expr);
            printf(") ");
            
            // Check if body is a block or single statement
            if(s->body && s->body->kind == STMT_BLOCK) {
                stmt_print(s->body, indent);
            } else if(s->body) {
                // Single statement - print inline without braces
                stmt_print(s->body, 0);
            }
            
            if(s->else_body) {
                printf(" else ");
                if(s->else_body->kind == STMT_BLOCK) {
                    stmt_print(s->else_body, indent);
                } else if(s->else_body->kind == STMT_IF_ELSE) {
                    // Else-if chain
                    stmt_print(s->else_body, indent);
                } else {
                    // Single statement - print inline without braces
                    stmt_print(s->else_body, 0);
                }
            } else {
                printf("\n");
            }
            break;
            
        case STMT_FOR:
            indent_print(indent);
            printf("for(");
            if(s->init_expr) expr_print(s->init_expr);
            printf(";");
            if(s->expr) expr_print(s->expr);
            printf(";");
            if(s->next_expr) expr_print(s->next_expr);
            printf(") ");
            
            // Check if body is a block or single statement
            if(s->body && s->body->kind == STMT_BLOCK) {
                stmt_print(s->body, indent);
            } else if(s->body) {
                // Single statement - print inline without braces
                stmt_print(s->body, 0);
            }
            printf("\n");
            break;
            
        case STMT_WHILE:
            indent_print(indent);
            printf("while(");
            expr_print(s->expr);
            printf(") ");
            
            // Check if body is a block or single statement
            if(s->body && s->body->kind == STMT_BLOCK) {
                stmt_print(s->body, indent);
            } else if(s->body) {
                // Single statement - print inline without braces
                stmt_print(s->body, 0);
            }
            printf("\n");
            break;
            
        case STMT_PRINT:
            indent_print(indent);
            printf("print ");
            expr_print(s->expr);
            printf(";\n");
            break;
            
        case STMT_RETURN:
            indent_print(indent);
            printf("return");
            if(s->expr) {
                printf(" ");
                expr_print(s->expr);
            }
            printf(";\n");
            break;
            
        case STMT_BLOCK:
            printf("{\n");
            stmt_print(s->body, indent + 1);
            indent_print(indent);
            printf("}\n");
            break;
    }
    
    if(s->next) {
        stmt_print(s->next, indent);
    }
}
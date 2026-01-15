#include "expr.h"
#include <stdlib.h>
#include <stdio.h>

struct expr * expr_create(expr_t kind, struct expr *left, struct expr *right) {
    struct expr *e = malloc(sizeof(*e));
    e->kind = kind;
    e->left = left;
    e->right = right;
    e->name = 0;
    e->literal_value = 0;
    e->string_literal = 0;
    e->symbol = 0;
    e->reg = -1;
    e->string_label = -1;
    return e;
}

struct expr * expr_create_name(const char *n) {
    struct expr *e = expr_create(EXPR_NAME, 0, 0);
    e->name = n;
    return e;
}

struct expr * expr_create_integer_literal(int c) {
    struct expr *e = expr_create(EXPR_INTEGER_LITERAL, 0, 0);
    e->literal_value = c;
    return e;
}

struct expr * expr_create_double_literal(const char *d) {
    struct expr *e = expr_create(EXPR_DOUBLE_LITERAL, 0, 0);
    e->string_literal = d;
    return e;
}

struct expr * expr_create_boolean_literal(int c) {
    struct expr *e = expr_create(EXPR_BOOLEAN_LITERAL, 0, 0);
    e->literal_value = c;
    return e;
}

struct expr * expr_create_char_literal(const char *c) {
    struct expr *e = expr_create(EXPR_CHAR_LITERAL, 0, 0);
    e->string_literal = c;
    return e;
}

struct expr * expr_create_string_literal(const char *str) {
    struct expr *e = expr_create(EXPR_STRING_LITERAL, 0, 0);
    e->string_literal = str;
    return e;
}

int expr_precedence(expr_t kind) {
    switch(kind) {
        case EXPR_ASSIGN:
            return 1;
        case EXPR_OR:
            return 2;
        case EXPR_AND:
            return 3;
        case EXPR_LT:
        case EXPR_LE:
        case EXPR_GT:
        case EXPR_GE:
        case EXPR_EQ:
        case EXPR_NE:
            return 4;
        case EXPR_ADD:
        case EXPR_SUB:
            return 5;
        case EXPR_MUL:
        case EXPR_DIV:
        case EXPR_MOD:
            return 6;
        case EXPR_EXP:
            return 7;
        case EXPR_NOT:
        case EXPR_NEG:
        case EXPR_HASH:
            return 8;
        case EXPR_INCREMENT:
        case EXPR_DECREMENT:
        case EXPR_SUBSCRIPT:
        case EXPR_CALL:
            return 9;
        default:
            return 10;
    }
}

static void expr_print_with_precedence(struct expr *e, int parent_precedence, int is_right) {
    if(!e) return;
    
    int my_precedence = expr_precedence(e->kind);
    int need_parens = 0;
    
    // Need parentheses if lower precedence than parent
    if(my_precedence < parent_precedence) {
        need_parens = 1;
    }
    // For right-associative exponentiation
    else if(e->kind == EXPR_EXP && is_right && my_precedence == parent_precedence) {
        need_parens = 0;
    }
    // For same precedence on right side of left-associative operators
    else if(my_precedence == parent_precedence && is_right && e->kind != EXPR_EXP) {
        need_parens = 1;
    }
    
    if(need_parens) printf("(");
    
    switch(e->kind) {
        case EXPR_ADD:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("+");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_SUB:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("-");
            // Add space if right side is unary minus to avoid "--"
            if(e->right && e->right->kind == EXPR_NEG) {
                printf(" ");
            }
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_MUL:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("*");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_DIV:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("/");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_MOD:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("%%");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_EXP:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("^");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_LT:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("<");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_LE:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("<=");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_GT:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf(">");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_GE:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf(">=");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_EQ:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("==");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_NE:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("!=");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_AND:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("&&");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_OR:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("||");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_ASSIGN:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("=");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_NOT:
            printf("!");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_NEG:
            printf("-");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_HASH:
            printf("#");
            expr_print_with_precedence(e->right, my_precedence, 1);
            break;
        case EXPR_INCREMENT:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("++");
            break;
        case EXPR_DECREMENT:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("--");
            break;
        case EXPR_SUBSCRIPT:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("[");
            expr_print(e->right);
            printf("]");
            break;
        case EXPR_CALL:
            expr_print_with_precedence(e->left, my_precedence, 0);
            printf("(");
            expr_print(e->right);
            printf(")");
            break;
        case EXPR_ARG:
            expr_print(e->left);
            if(e->right) {
                printf(", ");
                expr_print(e->right);
            }
            break;
        case EXPR_NAME:
            printf("%s", e->name); //different formatting
            break;
        case EXPR_INTEGER_LITERAL:
            printf("%d", e->literal_value);
            break;
        case EXPR_DOUBLE_LITERAL:
            printf("%s", e->string_literal);
            break;
        case EXPR_STRING_LITERAL:
            printf("%s", e->string_literal);
            break;
        case EXPR_CHAR_LITERAL:
            printf("%s", e->string_literal);
            break;
        case EXPR_BOOLEAN_LITERAL:
            printf("%s", e->literal_value ? "true" : "false");
            break;
    }
    
    if(need_parens) printf(")");
}

void expr_print(struct expr *e) {
    expr_print_with_precedence(e, 0, 0);
}

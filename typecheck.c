#include "typecheck.h"
#include "scope.h"
#include "symbol.h"
#include <stdio.h>
#include <stdlib.h>

int typecheck_error_count = 0;

// Track the current function being typechecked for return type checking
// 2 Pass through approach 
static struct type *current_function_return_type = NULL;

// Returns the type of the first return statement found, or NULL if none
struct type *infer_return_type_from_stmt(struct stmt *s) {
    if (!s) return NULL;
    
    switch (s->kind) {
        case STMT_RETURN:
            if (s->expr) {
                // Found a return with a value - infer its type
                return expr_typecheck(s->expr);
            } else {
                // Return with no value - void
                return type_create(TYPE_VOID, 0, 0);
            }
            break;
            
        case STMT_IF_ELSE:
            {
                // Check both branches
                struct type *body_type = infer_return_type_from_stmt(s->body);
                if (body_type) return body_type;
                
                struct type *else_type = infer_return_type_from_stmt(s->else_body);
                if (else_type) return else_type;
            }
            break;
            
        case STMT_FOR:
        case STMT_WHILE:
            {
                struct type *body_type = infer_return_type_from_stmt(s->body);
                if (body_type) return body_type;
            }
            break;
            
        case STMT_BLOCK:
            {
                struct type *body_type = infer_return_type_from_stmt(s->body);
                if (body_type) return body_type;
            }
            break;
            
        case STMT_DECL:
            // No returns in declarations
            break;
            
        case STMT_EXPR:
        case STMT_PRINT:
            // No returns
            break;
    }
    
    // Check next statement
    return infer_return_type_from_stmt(s->next);
}

// Helper function to copy a type structure
struct type * type_copy( struct type *t ) {
    if (!t) return NULL;
    
    struct type *copy = malloc(sizeof(*copy));
    copy->kind = t->kind;
    copy->subtype = type_copy(t->subtype);
    copy->params = t->params;  // Note: shallow copy of params
    copy->size = t->size;      // Note: shallow copy of size expr
    
    return copy;
}

// Helper function to check type equality
int type_equals( struct type *a, struct type *b ) {
    if (!a && !b) return 1;
    if (!a || !b) return 0;
    
    if (a->kind != b->kind) return 0;
    
    switch(a->kind) {
        case TYPE_VOID:
        case TYPE_BOOLEAN:
        case TYPE_CHARACTER:
        case TYPE_INTEGER:
        case TYPE_STRING:
        case TYPE_FLOAT:
        case TYPE_DOUBLE:
            return 1;
            
        case TYPE_ARRAY:
        case TYPE_CARRAY:
            return type_equals(a->subtype, b->subtype);
            
        case TYPE_FUNCTION:
            // Compare return types
            if (!type_equals(a->subtype, b->subtype)) return 0;
            
            // Compare parameters
            struct param_list *pa = a->params;
            struct param_list *pb = b->params;
            
            while (pa && pb) {
                if (!type_equals(pa->type, pb->type)) return 0;
                pa = pa->next;
                pb = pb->next;
            }
            
            // Both should be NULL (same number of params)
            return (pa == NULL && pb == NULL);
            
        case TYPE_AUTO:
            return 1;  // Auto types handled specially during resolution
    }
    
    return 0;
}

// Helper function to delete a type structure
void type_delete( struct type *t ) {
    if (!t) return;
    
    type_delete(t->subtype);
    // Note: params and size are not deeply deleted (shared with AST)
    free(t);
}

// Typecheck an expression and return its type
struct type * expr_typecheck( struct expr *e ) {
    if (!e) return NULL;
    
    struct type *lt = expr_typecheck(e->left);
    struct type *rt = expr_typecheck(e->right);
    struct type *result;
    
    switch(e->kind) {
        // Literals
        case EXPR_INTEGER_LITERAL:
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
            
        case EXPR_DOUBLE_LITERAL:
            result = type_create(TYPE_DOUBLE, 0, 0);
            break;
            
        case EXPR_STRING_LITERAL:
            result = type_create(TYPE_STRING, 0, 0);
            break;
            
        case EXPR_CHAR_LITERAL:
            result = type_create(TYPE_CHARACTER, 0, 0);
            break;
            
        case EXPR_BOOLEAN_LITERAL:
            result = type_create(TYPE_BOOLEAN, 0, 0);
            break;
            
        // Variable reference
        case EXPR_NAME:
            if (e->symbol) {
                result = type_copy(e->symbol->type);
            } else {
                // Error should have been caught in resolve
                result = type_create(TYPE_INTEGER, 0, 0);
            }
            break;
            
        // Arithmetic operators
        // Most work on integers only, but some (like ^) can work on doubles
        case EXPR_MOD:
            // Modulo only works on integers
            if (lt->kind != TYPE_INTEGER || rt->kind != TYPE_INTEGER) {
                printf("type error: modulo requires integer operands, got ");
                type_print(lt);
                printf(" and ");
                type_print(rt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
            
        case EXPR_ADD:
        case EXPR_SUB:
        case EXPR_MUL:
        case EXPR_DIV:
            // These work on integers or doubles, but both sides must match
            if (!type_equals(lt, rt)) {
                printf("type error: cannot use ");
                type_print(lt);
                printf(" (");
                expr_print(e->left);
                printf(") with operator and ");
                type_print(rt);
                printf(" (");
                expr_print(e->right);
                printf(")\n");
                typecheck_error_count++;
            }
            if (lt->kind != TYPE_INTEGER && lt->kind != TYPE_DOUBLE) {
                printf("type error: arithmetic operator requires integer or double operands\n");
                typecheck_error_count++;
                result = type_create(TYPE_INTEGER, 0, 0);
            } else {
                result = type_copy(lt);
            }
            break;
            
        case EXPR_EXP:
            // Exponentiation works on integers or doubles, both sides must match
            if (!type_equals(lt, rt)) {
                printf("type error: cannot use ");
                type_print(lt);
                printf(" (");
                expr_print(e->left);
                printf(") with operator and ");
                type_print(rt);
                printf(" (");
                expr_print(e->right);
                printf(")\n");
                typecheck_error_count++;
            }
            if (lt->kind != TYPE_INTEGER && lt->kind != TYPE_DOUBLE) {
                printf("type error: exponentiation requires integer or double operands\n");
                typecheck_error_count++;
                result = type_create(TYPE_INTEGER, 0, 0);
            } else {
                result = type_copy(lt);
            }
            break;
            
        // Comparison operators (integer or double)
        case EXPR_LT:
        case EXPR_LE:
        case EXPR_GT:
        case EXPR_GE:
            if (!type_equals(lt, rt)) {
                printf("type error: cannot compare ");
                type_print(lt);
                printf(" (");
                expr_print(e->left);
                printf(") to ");
                type_print(rt);
                printf(" (");
                expr_print(e->right);
                printf(")\n");
                typecheck_error_count++;
            }
            if (lt->kind != TYPE_INTEGER && lt->kind != TYPE_DOUBLE) {
                printf("type error: comparison requires integer or double operands, got ");
                type_print(lt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_BOOLEAN, 0, 0);
            break;
            
        // Equality operators (most types except void, array, function)
        case EXPR_EQ:
        case EXPR_NE:
            if (!type_equals(lt, rt)) {
                printf("type error: cannot compare ");
                type_print(lt);
                printf(" (");
                expr_print(e->left);
                printf(") to ");
                type_print(rt);
                printf(" (");
                expr_print(e->right);
                printf(")\n");
                typecheck_error_count++;
            }
            if (lt->kind == TYPE_VOID || lt->kind == TYPE_ARRAY || 
                lt->kind == TYPE_FUNCTION) {
                printf("type error: cannot use equality operators on ");
                type_print(lt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_BOOLEAN, 0, 0);
            break;
            
        // Boolean operators
        case EXPR_AND:
        case EXPR_OR:
            if (lt->kind != TYPE_BOOLEAN || rt->kind != TYPE_BOOLEAN) {
                printf("type error: logical operators require boolean operands, got ");
                type_print(lt);
                printf(" and ");
                type_print(rt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_BOOLEAN, 0, 0);
            break;
            
        case EXPR_NOT:
            if (rt->kind != TYPE_BOOLEAN) {
                printf("type error: logical NOT requires boolean operand, got ");
                type_print(rt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_BOOLEAN, 0, 0);
            break;
            
        // Unary operators
        case EXPR_NEG:
            if (rt->kind != TYPE_INTEGER && rt->kind != TYPE_DOUBLE) {
                printf("type error: unary negation requires integer or double, got ");
                type_print(rt);
                printf("\n");
                typecheck_error_count++;
                result = type_create(TYPE_INTEGER, 0, 0);
            } else {
                result = type_copy(rt);
            }
            break;
            
        case EXPR_INCREMENT:
        case EXPR_DECREMENT:
            if (lt->kind != TYPE_INTEGER) {
                printf("type error: increment/decrement requires integer, got ");
                type_print(lt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
            
        // Array length operator
        case EXPR_HASH:
            if (rt->kind != TYPE_ARRAY) {
                printf("type error: # operator requires array, got ");
                type_print(rt);
                printf("\n");
                typecheck_error_count++;
            }
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
            
        // Array subscript
        case EXPR_SUBSCRIPT:
            if (lt->kind != TYPE_ARRAY && lt->kind != TYPE_CARRAY) {
                printf("type error: subscript requires array, got ");
                type_print(lt);
                printf("\n");
                typecheck_error_count++;
                result = type_create(TYPE_INTEGER, 0, 0);
            } else {
                if (rt->kind != TYPE_INTEGER) {
                    printf("type error: array index must be integer, got ");
                    type_print(rt);
                    printf("\n");
                    typecheck_error_count++;
                }
                result = type_copy(lt->subtype);
            }
            break;
            
        /*              Function call                */ 
        case EXPR_CALL:
            if (lt->kind != TYPE_FUNCTION) {
                printf("type error: cannot call non-function ");
                type_print(lt);
                printf("\n");
                typecheck_error_count++;
                result = type_create(TYPE_INTEGER, 0, 0);
            } else {
                     
                    if (lt->subtype && lt->subtype->kind == TYPE_AUTO) {
                    
                    if (!current_function_return_type || 
                        current_function_return_type->kind != TYPE_AUTO) {
                        printf("type error: cannot call function with unresolved auto return type\n");
                        printf("  (function definition must appear before its use)\n");
                        typecheck_error_count++;
                        result = type_create(TYPE_INTEGER, 0, 0);
                        break;
                    }
                    // Otherwise, we're in inference mode (recursive call) - allow it
                    // Return auto as placeholder
                    result = type_create(TYPE_AUTO, 0, 0);
                    break;
                }
                
                // Check argument types match parameters
                struct param_list *param = lt->params;
                struct expr *arg = e->right;
                
                while (param && arg) {
                    struct type *arg_type;
                    // EXPR_ARG nodes have left/right for argument list
                    if (arg->kind == EXPR_ARG && arg->left) {
                        arg_type = expr_typecheck(arg->left);
                    } else {
                        // Single argument or direct expression
                        arg_type = expr_typecheck(arg);
                    }
                    
                    if (!type_equals(param->type, arg_type)) {
                        printf("type error: function argument has wrong type, expected ");
                        type_print(param->type);
                        printf(" but got ");
                        type_print(arg_type);
                        printf("\n");
                        typecheck_error_count++;
                    }
                    type_delete(arg_type);
                    param = param->next;
                    
                    // Move to next argument
                    if (arg->kind == EXPR_ARG) {
                        arg = arg->right;
                    } else {
                        arg = NULL;  // Single argument case
                    }
                }
                if (param || arg) {
                    printf("type error: wrong number of arguments in function call\n");
                    typecheck_error_count++;
                }
                
                result = type_copy(lt->subtype);
            }
            break;
            
        // Assignment
        case EXPR_ASSIGN:
            if (!type_equals(lt, rt)) {
                printf("type error: cannot assign "); //error message
                type_print(rt);
                printf(" (");
                expr_print(e->right);
                printf(") to ");
                type_print(lt);
                printf(" (");
                expr_print(e->left);
                printf(")\n");
                typecheck_error_count++;
            }
            result = type_copy(lt);
            break;
            
        // Argument list (for function calls)
        case EXPR_ARG:
            // Already handled in EXPR_CALL
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
            
        default:
            result = type_create(TYPE_INTEGER, 0, 0);
            break;
    }
    
    type_delete(lt);
    type_delete(rt);
    
    return result;
}

// Typecheck a statement
void stmt_typecheck( struct stmt *s ) {
    if (!s) return;
    
    struct type *t;
    switch(s->kind) {
        case STMT_DECL:
            decl_typecheck(s->decl);
            break;
            
        case STMT_EXPR:
            t = expr_typecheck(s->expr);
            type_delete(t);
            break;
            
        case STMT_IF_ELSE:
            t = expr_typecheck(s->expr);
            if (t->kind != TYPE_BOOLEAN) {
                printf("type error: if statement requires boolean condition, got ");
                type_print(t);
                printf("\n");
                typecheck_error_count++;
            }
            type_delete(t);
            stmt_typecheck(s->body);
            stmt_typecheck(s->else_body);
            break;
            
        case STMT_FOR:
            if (s->init_expr) {
                t = expr_typecheck(s->init_expr);
                type_delete(t);
            }
            if (s->expr) {
                t = expr_typecheck(s->expr);
                if (t->kind != TYPE_BOOLEAN) {
                    printf("type error: for loop condition requires boolean, got ");
                    type_print(t);
                    printf("\n");
                    typecheck_error_count++;
                }
                type_delete(t);
            }
            if (s->next_expr) {
                t = expr_typecheck(s->next_expr);
                type_delete(t);
            }
            stmt_typecheck(s->body);
            break;
            
        case STMT_WHILE:
            t = expr_typecheck(s->expr);
            if (t->kind != TYPE_BOOLEAN) {
                printf("type error: while loop requires boolean condition, got ");
                type_print(t);
                printf("\n");
                typecheck_error_count++;
            }
            type_delete(t);
            stmt_typecheck(s->body);
            break;
            
        case STMT_PRINT:
            // Print can handle any type
            t = expr_typecheck(s->expr);
            type_delete(t);
            break;
            
        case STMT_RETURN:
            // Check return type matches function signature
            if (s->expr) {
                t = expr_typecheck(s->expr);
                if (current_function_return_type) {
                    // If return type is auto, we're in inference mode - skip check
                    if (current_function_return_type->kind != TYPE_AUTO) {
                        if (!type_equals(current_function_return_type, t)) {
                            printf("type error: cannot return ");
                            type_print(t);
                            printf(" in function that returns ");
                            type_print(current_function_return_type);
                            printf("\n");
                            typecheck_error_count++;
                        }
                    }
                }
                type_delete(t);
            } else {
                // Return with no value
                if (current_function_return_type && 
                    current_function_return_type->kind != TYPE_VOID &&
                    current_function_return_type->kind != TYPE_AUTO) {
                    printf("type error: cannot return void in function that returns ");
                    type_print(current_function_return_type);
                    printf("\n");
                    typecheck_error_count++;
                }
            }
            break;
            
        case STMT_BLOCK:
            stmt_typecheck(s->body);
            break;
    }
    
    stmt_typecheck(s->next);
}

// Typecheck a declaration
void decl_typecheck( struct decl *d ) {
    if (!d) return;

    
    // Handle auto type inference for array element types
    if ((d->type->kind == TYPE_ARRAY || d->type->kind == TYPE_CARRAY) && 
        d->type->subtype && d->type->subtype->kind == TYPE_AUTO) {
        
        if (!d->value) {
            printf("type error: array %s with auto element type must have an initializer\n", d->name);
            typecheck_error_count++;
            // Set to integer as default
            type_delete(d->type->subtype);
            d->type->subtype = type_create(TYPE_INTEGER, 0, 0);
            if (d->symbol) {
                d->symbol->type->subtype = d->type->subtype;
            }
        } else {
            // Infer element type from first initializer element
            struct expr *first_elem = d->value;
            if (first_elem->kind == EXPR_ARG && first_elem->left) {
                first_elem = first_elem->left;
            }
            
            struct type *elem_type = expr_typecheck(first_elem);
            
            // Replace auto with inferred type
            type_delete(d->type->subtype);
            d->type->subtype = type_copy(elem_type);
            
            // Update symbol table
            if (d->symbol) {
                if (d->symbol->type->kind == TYPE_ARRAY || 
                    d->symbol->type->kind == TYPE_CARRAY) {
                    type_delete(d->symbol->type->subtype);
                    d->symbol->type->subtype = type_copy(elem_type);
                }
            }
            
            type_delete(elem_type);
        }
        
        // Continue to next declaration
        decl_typecheck(d->next);
        return;
    }

    // Handle auto type inference for variables
    // Handle auto type inference for variables with array initializers
    if (d->type->kind == TYPE_AUTO && d->type->params == NULL) {
        // This is a variable with auto type, not a function
        if (!d->value) {
            printf("type error: auto variable %s must have an initializer\n", d->name);
            typecheck_error_count++;
            // Set to integer as a default to continue
            type_delete(d->type);
            d->type = type_create(TYPE_INTEGER, 0, 0);
            if (d->symbol) {
                d->symbol->type = d->type;
            }
        } else {
            // Check if initializer is an array initializer (EXPR_ARG)
            if (d->value->kind == EXPR_ARG) {
                // Array initializer - count elements and infer type
                int count = 0;
                struct expr *temp = d->value;
                struct expr *first_elem = NULL;
                
                // Count elements and get first element
                while (temp) {
                    if (temp->kind == EXPR_ARG) {
                        if (!first_elem && temp->left) {
                            first_elem = temp->left;
                        }
                        count++;
                        temp = temp->right;
                    } else {
                        // Last element (not EXPR_ARG)
                        if (!first_elem) {
                            first_elem = temp;
                        }
                        count++;
                        break;
                    }
                }
                
                // Infer element type from first element
                struct type *elem_type = expr_typecheck(first_elem);
                
                // Create array type
                type_delete(d->type);
                d->type = type_create(TYPE_ARRAY, elem_type, 0);
                d->type->size = expr_create_integer_literal(count);
                
                // Update symbol table entry
                if (d->symbol) {
                    d->symbol->type = d->type;
                }
                
                // Don't continue - we need to do normal declaration checking below
            } else {
                // Single value initializer - infer type from value
                struct type *value_type = expr_typecheck(d->value);
                
                // Replace auto with inferred type
                type_delete(d->type);
                d->type = type_copy(value_type);
                
                // Update symbol table entry
                if (d->symbol) {
                    d->symbol->type = d->type;
                }
                
                type_delete(value_type);
            }
        }
        
        // After inference, continue with normal declaration checking
        // Fall through to the rest of the function
    }
    
    // Check for invalid type combinations
    if (d->type->kind == TYPE_FUNCTION) {
        // Handle auto return type for functions
        if (d->type->subtype && d->type->subtype->kind == TYPE_AUTO) {
            if (!d->code) {
                // Prototype with auto - this is OK now!
                // We'll infer the type when we see the definition
                // For now, just skip - no error
            } else {
                // Definition with auto - infer from return statements
                
                // First, set a temporary placeholder
                struct type *saved_return_type = current_function_return_type;
                current_function_return_type = d->type->subtype;  // Keep as AUTO for now
                
                // Typecheck the body to collect return types
                stmt_typecheck(d->code);
                
                // Now infer the actual return type from the function body
                struct type *inferred = infer_return_type_from_stmt(d->code);
                
                if (inferred) {
                    // Replace auto with inferred type in THIS declaration
                    type_delete(d->type->subtype);
                    d->type->subtype = type_copy(inferred);
                    
                    // Update the symbol table entry
                    // This is critical - it updates ALL declarations that share this symbol
                    if (d->symbol) {
                        if (d->symbol->type->kind == TYPE_FUNCTION && 
                            d->symbol->type->subtype->kind == TYPE_AUTO) {
                            // Update the symbol's type with the inferred type
                            type_delete(d->symbol->type->subtype);
                            d->symbol->type->subtype = type_copy(inferred);
                        }
                    }
                    
                    // Now re-typecheck with the correct return type
                    current_function_return_type = d->type->subtype;
                    stmt_typecheck(d->code);
                    
                    type_delete(inferred);
                } else {
                    printf("type error: cannot infer return type for function %s\n", d->name);
                    typecheck_error_count++;
                    // Set to integer as default
                    type_delete(d->type->subtype);
                    d->type->subtype = type_create(TYPE_INTEGER, 0, 0);
                    if (d->symbol) {
                        if (d->symbol->type->kind == TYPE_FUNCTION) {
                            type_delete(d->symbol->type->subtype);
                            d->symbol->type->subtype = type_create(TYPE_INTEGER, 0, 0);
                        }
                    }
                }
                
                current_function_return_type = saved_return_type;
                
                // Skip normal function body typechecking since we did it above
                decl_typecheck(d->next);
                return;
            }
        }
        
        // Check function return type
        if (d->type->subtype && d->type->subtype->kind == TYPE_ARRAY) {
            printf("type error: function %s cannot return array type\n", d->name);
            typecheck_error_count++;
        }
        if (d->type->subtype && d->type->subtype->kind == TYPE_FUNCTION) {
            printf("type error: function %s cannot return function type\n", d->name);
            typecheck_error_count++;
        }
        
        // Check parameters
        struct param_list *p = d->type->params;
        while (p) {
            if (p->type->kind == TYPE_AUTO) {
                printf("type error: parameter %s cannot have auto type\n", p->name);
                typecheck_error_count++;
            }
            if (p->type->kind == TYPE_FUNCTION) {
                printf("type error: parameter %s cannot be function type\n", p->name);
                typecheck_error_count++;
            }
            p = p->next;
        }
    }
    
    // Check array of functions
    if (d->type->kind == TYPE_ARRAY && d->type->subtype->kind == TYPE_FUNCTION) {
        printf("type error: cannot create array of functions\n");
        typecheck_error_count++;
    }
    
    // Check initializer
    if (d->value) {
        // Local array initializers not allowed (but global arrays can have them)
        if (d->symbol->kind == SYMBOL_LOCAL && 
            (d->type->kind == TYPE_ARRAY || d->type->kind == TYPE_CARRAY)) {
            printf("type error: local array %s cannot have initializer\n", d->name);
            typecheck_error_count++;
            // Don't continue typechecking this initializer
        } else {
            struct type *value_type = expr_typecheck(d->value);
            
            // Global variables must have constant initializers
            if (d->symbol->kind == SYMBOL_GLOBAL) {
                // Check if initializer is constant
                if (d->value->kind != EXPR_INTEGER_LITERAL &&
                    d->value->kind != EXPR_BOOLEAN_LITERAL &&
                    d->value->kind != EXPR_CHAR_LITERAL &&
                    d->value->kind != EXPR_STRING_LITERAL &&
                    d->value->kind != EXPR_DOUBLE_LITERAL &&
                    d->value->kind != EXPR_ARG) {  // Array initializer
                    printf("type error: global variable %s must have constant initializer\n", d->name);
                    typecheck_error_count++;
                }
            }
            
            // Check type compatibility (skip for array initializers which are EXPR_ARG)
            if (d->value->kind != EXPR_ARG && !type_equals(d->type, value_type)) {
                printf("type error: cannot initialize ");
                type_print(d->type);
                printf(" %s with ", d->name);
                type_print(value_type);
                printf("\n");
                typecheck_error_count++;
            }
            
            type_delete(value_type);
        }
    }
    
    // Typecheck function body recursively
    if (d->code) {
        // Save the current return type and set it for this function
        struct type *saved_return_type = current_function_return_type;
        current_function_return_type = d->type->subtype;
        
        stmt_typecheck(d->code);
        
        // Restore the previous return type
        current_function_return_type = saved_return_type;
    }
    
    decl_typecheck(d->next);
}
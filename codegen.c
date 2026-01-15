#include "codegen.h"
#include "scratch.h"
#include "label.h"
#include "symbol.h"
#include "type.h"
#include "stmt.h"
#include "expr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *output_file = NULL;

// Forward declarations
static void stmt_codegen(struct stmt *s);
static void expr_codegen(struct expr *e);
static const char *current_function_name = NULL; 

const char * symbol_codegen(struct symbol *s) {
    static char buf[256];
    
    switch(s->kind) {
        case SYMBOL_GLOBAL:
            return s->name;
        case SYMBOL_PARAM:
        case SYMBOL_LOCAL:
            // All go to sequential stack slots
            sprintf(buf, "-%d(%%rbp)", 8 * (s->which + 1));
            return buf;
    }
    return NULL;
}

void expr_codegen(struct expr *e) {
    if(!e) return;
    
    switch(e->kind) {
        case EXPR_INTEGER_LITERAL:
            e->reg = scratch_alloc();
            fprintf(output_file, "\tmovq $%d, %s\n", e->literal_value, scratch_name(e->reg));
            break;
            
        case EXPR_BOOLEAN_LITERAL:
            e->reg = scratch_alloc();
            fprintf(output_file, "\tmovq $%d, %s\n", e->literal_value ? 1 : 0, scratch_name(e->reg));
            break;
            
        case EXPR_CHAR_LITERAL:
            e->reg = scratch_alloc();
            
            int char_value = 0;
            if(e->string_literal && strlen(e->string_literal) >= 3) {
                if(e->string_literal[1] == '\\') {
                    // Escape sequence
                    switch(e->string_literal[2]) {
                        case 'n': char_value = 10; break;
                        case 't': char_value = 9; break;
                        case 'r': char_value = 13; break;
                        case '0': char_value = 0; break;
                        case '\\': char_value = 92; break;
                        case '\'': char_value = 39; break;
                        case '"': char_value = 34; break;
                        default: char_value = e->string_literal[2]; break;
                    }
                } else {
                    // Regular character
                    char_value = e->string_literal[1];
                }
            }
            fprintf(output_file, "\tmovq $%d, %s\n", char_value, scratch_name(e->reg));
            break;
            
        case EXPR_STRING_LITERAL:
            e->reg = scratch_alloc();
            int label = label_create();
            fprintf(output_file, ".data\n");
            fprintf(output_file, ".S%d:\n\t.string %s\n", label, e->string_literal);
            fprintf(output_file, ".text\n");
            fprintf(output_file, "\tmovq $.S%d, %s\n", label, scratch_name(e->reg));
            e->string_label = label;
            break;
            
        case EXPR_NAME:
    e->reg = scratch_alloc();

    if(e->symbol && (e->symbol->type->kind == TYPE_ARRAY || 
                    e->symbol->type->kind == TYPE_CARRAY)) {
        if(e->symbol->kind == SYMBOL_GLOBAL) {
            // Global array - load address, then skip to data (past size)
            if(e->symbol->type->kind == TYPE_ARRAY) {
                fprintf(output_file, "\tleaq %s(%%rip), %s\n", 
                        e->symbol->name, scratch_name(e->reg));
                fprintf(output_file, "\taddq $8, %s\n", scratch_name(e->reg));  // Point to data
            } else {
                // carray - no header
                fprintf(output_file, "\tleaq %s(%%rip), %s\n", 
                        e->symbol->name, scratch_name(e->reg));
            }
        } else if(e->symbol->kind == SYMBOL_PARAM) {
            // Array parameter - load the pointer value
            fprintf(output_file, "\tmovq %s, %s\n", 
                    symbol_codegen(e->symbol), scratch_name(e->reg));
        } else {
            // Local array - compute address
            fprintf(output_file, "\tleaq %s, %s\n", 
                    symbol_codegen(e->symbol), scratch_name(e->reg));
        }
    } else {
        // Regular variable - load value
        fprintf(output_file, "\tmovq %s, %s\n", 
                symbol_codegen(e->symbol), scratch_name(e->reg));
    }
    break;
            
        case EXPR_ADD:
            expr_codegen(e->left);
            expr_codegen(e->right);
            fprintf(output_file, "\taddq %s, %s\n", scratch_name(e->left->reg), scratch_name(e->right->reg));
            e->reg = e->right->reg;
            scratch_free(e->left->reg);
            break;
            
        case EXPR_SUB:
            expr_codegen(e->left);
            expr_codegen(e->right);
            // Note: subq src, dst computes dst = dst - src
            // We want left - right, so we need right = left - right
            fprintf(output_file, "\tsubq %s, %s\n", scratch_name(e->right->reg), scratch_name(e->left->reg));
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
            
        case EXPR_MUL:
            expr_codegen(e->left);
            expr_codegen(e->right);
            // imul requires one operand to be in rax
            fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->left->reg));
            fprintf(output_file, "\timulq %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tmovq %%rax, %s\n", scratch_name(e->left->reg));
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
            
        case EXPR_DIV:
            expr_codegen(e->left);
            expr_codegen(e->right);
            // Save divisor to a different register before cqto
            fprintf(output_file, "\tmovq %s, %%r15\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tcqto\n");
            fprintf(output_file, "\tidivq %%r15\n");
            fprintf(output_file, "\tmovq %%rax, %s\n", scratch_name(e->left->reg));
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;

        case EXPR_MOD:
            expr_codegen(e->left);
            expr_codegen(e->right);
            // Save divisor to a different register before cqto
            fprintf(output_file, "\tmovq %s, %%r15\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tcqto\n");
            fprintf(output_file, "\tidivq %%r15\n");
            fprintf(output_file, "\tmovq %%rdx, %s\n", scratch_name(e->left->reg));
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
        case EXPR_EXP:
            expr_codegen(e->left);   // base
            expr_codegen(e->right);  // exponent
            
            // Exponentiation using multiplication loop
            int loop_label = label_create();
            int done_label = label_create();
            
            // Save the base and exponent to memory or use rax/rdx safely
            // Use imul with rax for multiplication
            fprintf(output_file, "\tmovq $1, %%rax\n");  // result = 1
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tje .L%d\n", done_label);
            
            fprintf(output_file, ".L%d:\n", loop_label);
            fprintf(output_file, "\timulq %s\n", scratch_name(e->left->reg));  // rax *= base
            fprintf(output_file, "\tdecq %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tjg .L%d\n", loop_label);
            
            fprintf(output_file, ".L%d:\n", done_label);
            fprintf(output_file, "\tmovq %%rax, %s\n", scratch_name(e->left->reg));
            
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
        case EXPR_LT:
        case EXPR_LE:
        case EXPR_GT:
        case EXPR_GE:
        case EXPR_EQ:
        case EXPR_NE: { //ALL EXECUTE THE SAME BLOCK OF CODE FOR EFFICIENCY
            expr_codegen(e->left);
            expr_codegen(e->right);
            
            // Compare and set based on condition
            fprintf(output_file, "\tcmpq %s, %s\n", scratch_name(e->right->reg), scratch_name(e->left->reg));
            
            int true_label = label_create();
            int done_label = label_create();
            
            // Jump to true label based on comparison
            switch(e->kind) {
                case EXPR_LT:
                    fprintf(output_file, "\tjl .L%d\n", true_label);
                    break;
                case EXPR_LE:
                    fprintf(output_file, "\tjle .L%d\n", true_label);
                    break;
                case EXPR_GT:
                    fprintf(output_file, "\tjg .L%d\n", true_label);
                    break;
                case EXPR_GE:
                    fprintf(output_file, "\tjge .L%d\n", true_label);
                    break;
                case EXPR_EQ:
                    fprintf(output_file, "\tje .L%d\n", true_label);
                    break;
                case EXPR_NE:
                    fprintf(output_file, "\tjne .L%d\n", true_label);
                    break;
                default:
                    break;
            }
            
            // False case
            fprintf(output_file, "\tmovq $0, %s\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tjmp .L%d\n", done_label);
            
            // True case
            fprintf(output_file, ".L%d:\n", true_label);
            fprintf(output_file, "\tmovq $1, %s\n", scratch_name(e->left->reg));
            
            fprintf(output_file, ".L%d:\n", done_label);
            
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
        }
            
        case EXPR_AND: {
            // Short-circuit evaluation
            expr_codegen(e->left);
            
            int false_label = label_create();
            int done_label = label_create();
            
            // If left is false, jump to false label
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tje .L%d\n", false_label);
            
            // Left is true, evaluate right
            expr_codegen(e->right);
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tje .L%d\n", false_label);
            
            // Both true
            fprintf(output_file, "\tmovq $1, %s\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tjmp .L%d\n", done_label);
            
            // False case
            fprintf(output_file, ".L%d:\n", false_label);
            fprintf(output_file, "\tmovq $0, %s\n", scratch_name(e->left->reg));
            
            fprintf(output_file, ".L%d:\n", done_label);
            
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
        }
            
        case EXPR_OR: {
            // Short-circuit evaluation
            expr_codegen(e->left);
            
            int true_label = label_create();
            int done_label = label_create();
            
            // If left is true, jump to true label
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tjne .L%d\n", true_label);
            
            // Left is false, evaluate right
            expr_codegen(e->right);
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tjne .L%d\n", true_label);
            
            // Both false
            fprintf(output_file, "\tmovq $0, %s\n", scratch_name(e->left->reg));
            fprintf(output_file, "\tjmp .L%d\n", done_label);
            
            // True case
            fprintf(output_file, ".L%d:\n", true_label);
            fprintf(output_file, "\tmovq $1, %s\n", scratch_name(e->left->reg));
            
            fprintf(output_file, ".L%d:\n", done_label);
            
            e->reg = e->left->reg;
            scratch_free(e->right->reg);
            break;
        }
            
        case EXPR_NOT:
            expr_codegen(e->right);
            
            int true_label2 = label_create();
            int done_label2 = label_create();
            
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tje .L%d\n", true_label2);
            
            // Was true, make it false
            fprintf(output_file, "\tmovq $0, %s\n", scratch_name(e->right->reg));
            fprintf(output_file, "\tjmp .L%d\n", done_label2);
            
            // Was false, make it true
            fprintf(output_file, ".L%d:\n", true_label2);
            fprintf(output_file, "\tmovq $1, %s\n", scratch_name(e->right->reg));
            
            fprintf(output_file, ".L%d:\n", done_label2);
            
            e->reg = e->right->reg;
            break;
            
        case EXPR_NEG:
            expr_codegen(e->right);
            fprintf(output_file, "\tnegq %s\n", scratch_name(e->right->reg));
            e->reg = e->right->reg;
            break;
            
        case EXPR_ASSIGN:
            expr_codegen(e->right);
            if(e->left->kind == EXPR_NAME) {
                fprintf(output_file, "\tmovq %s, %s\n", scratch_name(e->right->reg), symbol_codegen(e->left->symbol));
                e->reg = e->right->reg;


            } else if(e->left->kind == EXPR_SUBSCRIPT) {
                // Array assignment: arr[index] = value
                expr_codegen(e->left->right); // Index first
                
                // Get the base address of the array
                if(e->left->left->kind == EXPR_NAME) {
                    struct type *arr_type = e->left->left->symbol->type;
                    
                    // For TYPE_ARRAY, do bounds checking
                    if(arr_type->kind == TYPE_ARRAY) {
                        int bounds_ok = label_create();
                        int bounds_error = label_create();
                        
                        // Check if index < 0
                        fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->left->right->reg));
                        fprintf(output_file, "\tjl .L%d\n", bounds_error);
                        
                        // Get array size and check if index < size
                        if(e->left->left->symbol->kind == SYMBOL_PARAM) {
                            // Parameter: size is at array[-1]
                            fprintf(output_file, "\tmovq %s, %%rax\n", symbol_codegen(e->left->left->symbol));
                            fprintf(output_file, "\tmovq -8(%%rax), %%r15\n");
                            fprintf(output_file, "\tcmpq %%r15, %s\n", scratch_name(e->left->right->reg));
                            fprintf(output_file, "\tjge .L%d\n", bounds_error);
                            fprintf(output_file, ".L%d:\n", bounds_ok);
                            
                        } else if(e->left->left->symbol->kind == SYMBOL_GLOBAL) {
                            // Global: size is at array[0]
                            fprintf(output_file, "\tleaq %s(%%rip), %%rax\n", e->left->left->symbol->name);
                            fprintf(output_file, "\tmovq (%%rax), %%r15\n");
                            fprintf(output_file, "\tcmpq %%r15, %s\n", scratch_name(e->left->right->reg));
                            fprintf(output_file, "\tjge .L%d\n", bounds_error);
                            fprintf(output_file, ".L%d:\n", bounds_ok);
                            fprintf(output_file, "\taddq $8, %%rax\n");  // Skip size header
                            
                        } else {
                            // Local
                            fprintf(output_file, "\tleaq %s, %%rax\n", symbol_codegen(e->left->left->symbol));
                            if(arr_type->size) {
                                fprintf(output_file, "\tcmpq $%d, %s\n", 
                                        arr_type->size->literal_value, scratch_name(e->left->right->reg));
                                fprintf(output_file, "\tjge .L%d\n", bounds_error);
                                fprintf(output_file, ".L%d:\n", bounds_ok);
                            }
                        }
                        
                        // Calculate offset and store
                        fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->left->right->reg));
                        fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->left->right->reg));
                        fprintf(output_file, "\tmovq %s, (%%rax)\n", scratch_name(e->right->reg));
                        
                        scratch_free(e->left->right->reg);
                        e->reg = e->right->reg;
                        
                        // Add bounds error handler
                        int skip_error = label_create();
                        fprintf(output_file, "\tjmp .L%d\n", skip_error);
                        fprintf(output_file, ".L%d:\n", bounds_error);
                        fprintf(output_file, "\tcall print_bounds_error\n");
                        fprintf(output_file, "\tmovq $1, %%rdi\n");
                        fprintf(output_file, "\tcall exit\n");
                        fprintf(output_file, ".L%d:\n", skip_error);
                        
                    } else {
                        // carray or other - no bounds checking
                        if(e->left->left->symbol->kind == SYMBOL_PARAM) {
                            fprintf(output_file, "\tmovq %s, %%rax\n", symbol_codegen(e->left->left->symbol));
                        } else if(e->left->left->symbol->kind == SYMBOL_GLOBAL) {
                            fprintf(output_file, "\tleaq %s(%%rip), %%rax\n", e->left->left->symbol->name);
                        } else {
                            fprintf(output_file, "\tleaq %s, %%rax\n", symbol_codegen(e->left->left->symbol));
                        }
                        
                        fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->left->right->reg));
                        fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->left->right->reg));
                        fprintf(output_file, "\tmovq %s, (%%rax)\n", scratch_name(e->right->reg));
                        
                        scratch_free(e->left->right->reg);
                        e->reg = e->right->reg;
                    }
                } else {
                    // Complex expression
                    expr_codegen(e->left->left);
                    fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->left->left->reg));
                    scratch_free(e->left->left->reg);
                    
                    fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->left->right->reg));
                    fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->left->right->reg));
                    fprintf(output_file, "\tmovq %s, (%%rax)\n", scratch_name(e->right->reg));
                    
                    scratch_free(e->left->right->reg);
                    e->reg = e->right->reg;
                }
            }
            





            break;
            
        case EXPR_SUBSCRIPT:
            // Array subscript: arr[index]
            expr_codegen(e->right); // Index
            
            // Get the base address of the array
            if(e->left->kind == EXPR_NAME) {
                struct type *arr_type = e->left->symbol->type;
                
                if(arr_type->kind == TYPE_ARRAY) {
                    int bounds_ok = label_create();
                    int bounds_error = label_create();
                    
                    // Check if index < 0
                    fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(e->right->reg));
                    fprintf(output_file, "\tjl .L%d\n", bounds_error);
                    
                    // Get array size and check if index < size
                    if(e->left->symbol->kind == SYMBOL_PARAM) {
                        // Parameter: size is at array[-1]
                        fprintf(output_file, "\tmovq %s, %%rax\n", symbol_codegen(e->left->symbol));
                        fprintf(output_file, "\tmovq -8(%%rax), %%r15\n");  // Load size into r15
                        fprintf(output_file, "\tcmpq %%r15, %s\n", scratch_name(e->right->reg));
                        fprintf(output_file, "\tjge .L%d\n", bounds_error);
                        
                        // Bounds OK - rax already has pointer to data
                        fprintf(output_file, ".L%d:\n", bounds_ok);
                        
                    } else if(e->left->symbol->kind == SYMBOL_GLOBAL) {
                        // Global: size is at array[0], data starts at array[8]
                        fprintf(output_file, "\tleaq %s(%%rip), %%rax\n", e->left->symbol->name);
                        fprintf(output_file, "\tmovq (%%rax), %%r15\n");  // Load size
                        fprintf(output_file, "\tcmpq %%r15, %s\n", scratch_name(e->right->reg));
                        fprintf(output_file, "\tjge .L%d\n", bounds_error);
                        
                        // Bounds OK - skip to data
                        fprintf(output_file, ".L%d:\n", bounds_ok);
                        fprintf(output_file, "\taddq $8, %%rax\n");  // Skip size header
                        
                    } else {
                        // Local: use compile-time size
                        fprintf(output_file, "\tleaq %s, %%rax\n", symbol_codegen(e->left->symbol));
                        if(arr_type->size) {
                            fprintf(output_file, "\tcmpq $%d, %s\n", 
                                    arr_type->size->literal_value, scratch_name(e->right->reg));
                            fprintf(output_file, "\tjge .L%d\n", bounds_error);
                            fprintf(output_file, ".L%d:\n", bounds_ok);
                        }
                    }
                    
                    // Calculate offset and access
                    fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->right->reg));
                    fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->right->reg));
                    fprintf(output_file, "\tmovq (%%rax), %s\n", scratch_name(e->right->reg));
                    e->reg = e->right->reg;
                    
                    // Add bounds error handler (will jump here if out of bounds)
                    int skip_error = label_create();
                    fprintf(output_file, "\tjmp .L%d\n", skip_error);
                    fprintf(output_file, ".L%d:\n", bounds_error);
                    fprintf(output_file, "\tcall print_bounds_error\n");
                    fprintf(output_file, "\tmovq $1, %%rdi\n");
                    fprintf(output_file, "\tcall exit\n");
                    fprintf(output_file, ".L%d:\n", skip_error);
                    
                } else if(arr_type->kind == TYPE_CARRAY) {
                    // carray - NO bounds checking (unsafe, like C)
                    if(e->left->symbol->kind == SYMBOL_PARAM) {
                        fprintf(output_file, "\tmovq %s, %%rax\n", symbol_codegen(e->left->symbol));
                    } else if(e->left->symbol->kind == SYMBOL_GLOBAL) {
                        fprintf(output_file, "\tleaq %s(%%rip), %%rax\n", e->left->symbol->name);
                    } else {
                        fprintf(output_file, "\tleaq %s, %%rax\n", symbol_codegen(e->left->symbol));
                    }
                    
                    // Calculate offset and access (no bounds check)
                    fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->right->reg));
                    fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->right->reg));
                    fprintf(output_file, "\tmovq (%%rax), %s\n", scratch_name(e->right->reg));
                    e->reg = e->right->reg;
                }
            } else {
                // Complex expression - evaluate it (no bounds check possible)
                expr_codegen(e->left);
                fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->left->reg));
                scratch_free(e->left->reg);
                
                fprintf(output_file, "\timulq $8, %s\n", scratch_name(e->right->reg));
                fprintf(output_file, "\taddq %s, %%rax\n", scratch_name(e->right->reg));
                fprintf(output_file, "\tmovq (%%rax), %s\n", scratch_name(e->right->reg));
                e->reg = e->right->reg;
            }
            break;


            case EXPR_HASH:
                // Array length operator: #arr
                expr_codegen(e->right);
                
                if(e->right->kind == EXPR_NAME && e->right->symbol) {
                    struct type *t = e->right->symbol->type;
                    
                    if(t->kind == TYPE_ARRAY) {
                        if(e->right->symbol->kind == SYMBOL_PARAM) {
                            // Parameter: size is at array[-1]
                            fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(e->right->reg));
                            fprintf(output_file, "\tmovq -8(%%rax), %s\n", scratch_name(e->right->reg));
                            e->reg = e->right->reg;
                        } else if(e->right->symbol->kind == SYMBOL_GLOBAL) {
                            // Global: size is at array[0]
                            fprintf(output_file, "\tmovq %s(%%rip), %s\n", 
                                    e->right->symbol->name, scratch_name(e->right->reg));
                            e->reg = e->right->reg;
                        } else {
                            // Local: compile-time size
                            if(t->size) {
                                int size = t->size->literal_value;
                                fprintf(output_file, "\tmovq $%d, %s\n", size, scratch_name(e->right->reg));
                                e->reg = e->right->reg;
                            } else {
                                fprintf(stderr, "codegen error: local array without size\n");
                                exit(1);
                            }
                        }
                    } else {
                        fprintf(stderr, "codegen error: # operator requires array\n");
                        exit(1);
                    }
                }
                break;



        case EXPR_CALL: {
            // Function call
            // Evaluate arguments and move to argument registers
            struct expr *arg = e->right;
            int arg_count = 0;
            int arg_regs[6];
            
            // Evaluate all arguments first
            while(arg && arg_count < 6) {
                if(arg->kind == EXPR_ARG) {
                    expr_codegen(arg->left);
                    arg_regs[arg_count++] = arg->left->reg;
                    arg = arg->right;
                } else {
                    expr_codegen(arg);
                    arg_regs[arg_count++] = arg->reg;
                    break;
                }
            }
            
            if(arg_count > 6) {
                fprintf(stderr, "error: too many arguments to function\n");
                exit(1);
            }
            
            
            const char *temp_regs[] = {"%r10", "%r11", "%r12", "%r13", "%r14", "%r15"};
            
            for(int i = 0; i < arg_count; i++) {
                fprintf(output_file, "\tmovq %s, %s\n", scratch_name(arg_regs[i]), temp_regs[i]);
                scratch_free(arg_regs[i]);
            }
            
            // Now move from temp registers to argument registers
            const char *arg_reg_names[] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};
            for(int i = 0; i < arg_count; i++) {
                fprintf(output_file, "\tmovq %s, %s\n", temp_regs[i], arg_reg_names[i]);
            }
            
            // Save ALL caller-saved scratch registers before the call
            fprintf(output_file, "\tpushq %%rbx\n");
            fprintf(output_file, "\tpushq %%r10\n");
            fprintf(output_file, "\tpushq %%r11\n");
            fprintf(output_file, "\tpushq %%r12\n");
            fprintf(output_file, "\tpushq %%r13\n");
            fprintf(output_file, "\tpushq %%r14\n");
            fprintf(output_file, "\tpushq %%r15\n");

            // Call the function
            fprintf(output_file, "\tcall %s\n", e->left->name);

            // Restore all saved registers
            fprintf(output_file, "\tpopq %%r15\n");
            fprintf(output_file, "\tpopq %%r14\n");
            fprintf(output_file, "\tpopq %%r13\n");
            fprintf(output_file, "\tpopq %%r12\n");
            fprintf(output_file, "\tpopq %%r11\n");
            fprintf(output_file, "\tpopq %%r10\n");
            fprintf(output_file, "\tpopq %%rbx\n");

            // Move return value to a scratch register
            e->reg = scratch_alloc();
            fprintf(output_file, "\tmovq %%rax, %s\n", scratch_name(e->reg));
            break;
        }
            
        case EXPR_INCREMENT:
            expr_codegen(e->left);
            fprintf(output_file, "\tincq %s\n", symbol_codegen(e->left->symbol));
            e->reg = e->left->reg;
            break;
            
        case EXPR_DECREMENT:
            expr_codegen(e->left);
            fprintf(output_file, "\tdecq %s\n", symbol_codegen(e->left->symbol));
            e->reg = e->left->reg;
            break;
            
        case EXPR_ARG:
            // Arguments are handled in EXPR_CALL
            break;
            
        default:
            fprintf(stderr, "codegen error: unknown expression type %d\n", e->kind);
            exit(1);
    }
}

void stmt_codegen(struct stmt *s) {
    if(!s) return;
    
    switch(s->kind) {
        case STMT_EXPR:
            expr_codegen(s->expr);
            if(s->expr) scratch_free(s->expr->reg);
            break;
            
        case STMT_IF_ELSE: {
            expr_codegen(s->expr);
            
            int else_label = label_create();
            int done_label = label_create();
            
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(s->expr->reg));
            scratch_free(s->expr->reg);
            
            fprintf(output_file, "\tje .L%d\n", else_label);
            
            // True body
            stmt_codegen(s->body);
            fprintf(output_file, "\tjmp .L%d\n", done_label);
            
            // Else body
            fprintf(output_file, ".L%d:\n", else_label);
            if(s->else_body) {
                stmt_codegen(s->else_body);
            }
            
            fprintf(output_file, ".L%d:\n", done_label);
            break;
        }
            
        case STMT_FOR: {
            int top_label = label_create();
            int done_label = label_create();
            
            // Initialization
            if(s->init_expr) {
                expr_codegen(s->init_expr);
                scratch_free(s->init_expr->reg);
            }
            
            // Top of loop
            fprintf(output_file, ".L%d:\n", top_label);
            
            // Condition
            if(s->expr) {
                expr_codegen(s->expr);
                fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(s->expr->reg));
                scratch_free(s->expr->reg);
                fprintf(output_file, "\tje .L%d\n", done_label);
            }
            
            // Body
            stmt_codegen(s->body);
            
            // Next expression
            if(s->next_expr) {
                expr_codegen(s->next_expr);
                scratch_free(s->next_expr->reg);
            }
            
            fprintf(output_file, "\tjmp .L%d\n", top_label);
            fprintf(output_file, ".L%d:\n", done_label);
            break;
        }
            
        case STMT_WHILE: {
            int top_label = label_create();
            int done_label = label_create();
            
            fprintf(output_file, ".L%d:\n", top_label);
            
            expr_codegen(s->expr);
            fprintf(output_file, "\tcmpq $0, %s\n", scratch_name(s->expr->reg));
            scratch_free(s->expr->reg);
            fprintf(output_file, "\tje .L%d\n", done_label);
            
            stmt_codegen(s->body);
            
            fprintf(output_file, "\tjmp .L%d\n", top_label);
            fprintf(output_file, ".L%d:\n", done_label);
            break;
        }
            
        case STMT_PRINT: { 
            struct expr *arg = s->expr;
            
            while(arg) {
                struct expr *current;
                
                if(arg->kind == EXPR_ARG) {
                    current = arg->left;
                    arg = arg->right;
                } else {
                    current = arg;
                    arg = NULL;
                }
                
                expr_codegen(current);
                
                // Determine type - need better logic for array subscripts
                if(current->kind == EXPR_STRING_LITERAL) {
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    fprintf(output_file, "\tcall print_string\n");
                } else if(current->kind == EXPR_CHAR_LITERAL) {
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    fprintf(output_file, "\tcall print_character\n");
                } else if(current->kind == EXPR_INTEGER_LITERAL) {
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    fprintf(output_file, "\tcall print_integer\n");
                } else if(current->kind == EXPR_BOOLEAN_LITERAL) {
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    fprintf(output_file, "\tcall print_boolean\n");
                } else if(current->kind == EXPR_SUBSCRIPT) {
                    // Array subscript - check the element type of the array
                    if(current->left->kind == EXPR_NAME && current->left->symbol) {
                        struct type *array_type = current->left->symbol->type;
                        if(array_type->kind == TYPE_ARRAY || array_type->kind == TYPE_CARRAY) {
                            struct type *elem_type = array_type->subtype;
                            
                            fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                            
                            if(elem_type->kind == TYPE_STRING) {
                                fprintf(output_file, "\tcall print_string\n");
                            } else if(elem_type->kind == TYPE_CHARACTER) {
                                fprintf(output_file, "\tcall print_character\n");
                            } else if(elem_type->kind == TYPE_BOOLEAN) {
                                fprintf(output_file, "\tcall print_boolean\n");
                            } else {
                                fprintf(output_file, "\tcall print_integer\n");
                            }
                        } else {
                            // Fallback
                            fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                            fprintf(output_file, "\tcall print_integer\n");
                        }
                    } else {
                        // Fallback
                        fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                        fprintf(output_file, "\tcall print_integer\n");
                    }
                } else if(current->kind == EXPR_NAME && current->symbol) {
                    struct type *t = current->symbol->type;
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    
                    if(t->kind == TYPE_STRING) {
                        fprintf(output_file, "\tcall print_string\n");
                    } else if(t->kind == TYPE_CHARACTER) {
                        fprintf(output_file, "\tcall print_character\n");
                    } else if(t->kind == TYPE_BOOLEAN) {
                        fprintf(output_file, "\tcall print_boolean\n");
                    } else {
                        fprintf(output_file, "\tcall print_integer\n");
                    }
                } else {
                    // Default to integer
                    fprintf(output_file, "\tmovq %s, %%rdi\n", scratch_name(current->reg));
                    fprintf(output_file, "\tcall print_integer\n");
                }
                
                scratch_free(current->reg);
            }
            break;
        }
            
        case STMT_RETURN:
            if(s->expr) {
                expr_codegen(s->expr);
                fprintf(output_file, "\tmovq %s, %%rax\n", scratch_name(s->expr->reg));
                scratch_free(s->expr->reg);
            }
            // Jump to function epilogue
            fprintf(output_file, "\tjmp .%s_epilogue\n", current_function_name);  // ← FIXED!
            break;
            
        case STMT_BLOCK:
            stmt_codegen(s->body);
            break;
            
        case STMT_DECL:
            // Local declarations handled separately
            if(s->decl && s->decl->value) {
                expr_codegen(s->decl->value);
                fprintf(output_file, "\tmovq %s, %s\n", 
                        scratch_name(s->decl->value->reg), 
                        symbol_codegen(s->decl->symbol));
                scratch_free(s->decl->value->reg);
            }
            break;
    }
    
    stmt_codegen(s->next);
}

static int count_locals(struct stmt *s) {
    int count = 0;
    
    while(s) {
        if(s->kind == STMT_DECL) {
            count++;
        } else if(s->kind == STMT_BLOCK) {
            count += count_locals(s->body);
        }
        s = s->next;
    }
    
    return count;
}

void decl_codegen(struct decl *d, FILE *output) {
    if(!d) return;
    
    output_file = output;
    
    fprintf(output_file, ".text\n");
    if(d->type->kind == TYPE_FUNCTION) {
    if(!d->code) {
            decl_codegen(d->next, output);
            return;
        }
        
        // Function
        current_function_name = d->name;  
        fprintf(output_file, ".globl %s\n", d->name);
        fprintf(output_file, "%s:\n", d->name);
        
        // Prologue
        fprintf(output_file, "\tpushq %%rbp\n");
        fprintf(output_file, "\tmovq %%rsp, %%rbp\n");
        
        // Save parameter registers to stack
        fprintf(output_file, "\tpushq %%rdi\n");
        fprintf(output_file, "\tpushq %%rsi\n");
        fprintf(output_file, "\tpushq %%rdx\n");
        fprintf(output_file, "\tpushq %%rcx\n");
        fprintf(output_file, "\tpushq %%r8\n");
        fprintf(output_file, "\tpushq %%r9\n");
        
        // Allocate space for local variables + alignment
        int local_count = count_locals(d->code);
        int local_space = local_count * 8;
        
        if((local_space / 8) % 2 == 0) {
            local_space += 8;  // Add padding for alignment
        }
        
        if(local_space > 0) {
            fprintf(output_file, "\tsubq $%d, %%rsp\n", local_space);
        }
        
        // Generate body
        stmt_codegen(d->code);
        
        // Epilogue
        fprintf(output_file, ".%s_epilogue:\n", d->name);
        if(local_space > 0) {
            fprintf(output_file, "\taddq $%d, %%rsp\n", local_space);
        }
        fprintf(output_file, "\tpopq %%r9\n");
        fprintf(output_file, "\tpopq %%r8\n");
        fprintf(output_file, "\tpopq %%rcx\n");
        fprintf(output_file, "\tpopq %%rdx\n");
        fprintf(output_file, "\tpopq %%rsi\n");
        fprintf(output_file, "\tpopq %%rdi\n");
        fprintf(output_file, "\tpopq %%rbp\n");
        fprintf(output_file, "\tret\n\n");
    }
    
    else if(d->type->kind == TYPE_ARRAY || d->type->kind == TYPE_CARRAY) {
        // Global array or carray
        fprintf(output_file, ".data\n");
        
        if(d->value) {
            struct expr *init = d->value;
            struct type *elem_type = d->type->subtype;
            
            // Count elements
            int count = 0;
            struct expr *temp = init;
            while(temp) {
                count++;
                if(temp->kind == EXPR_ARG) {
                    temp = temp->right;
                } else {
                    break;
                }
            }
            
            // For string arrays, create all string labels FIRST
            int *string_labels = NULL;
            if(elem_type->kind == TYPE_STRING) {
                string_labels = malloc(count * sizeof(int));
                
                // Create string labels
                temp = init;
                int idx = 0;
                while(temp) {
                    struct expr *current = temp;
                    if(temp->kind == EXPR_ARG) {
                        current = temp->left;
                        temp = temp->right;
                    } else {
                        temp = NULL;
                    }
                    
                    string_labels[idx] = label_create();
                    if(current && current->kind == EXPR_STRING_LITERAL) {
                        fprintf(output_file, ".S%d:\n\t.string %s\n", 
                                string_labels[idx], current->string_literal);
                    }
                    idx++;
                }
            }
            
            // now create the array itself
            if(d->type->kind == TYPE_ARRAY) {
                fprintf(output_file, ".globl %s\n", d->name);
                fprintf(output_file, "%s:\n", d->name);
                fprintf(output_file, "\t.quad %d\n", count);  // Size header
            } else {
                // carray - no size header
                fprintf(output_file, ".globl %s\n", d->name);
                fprintf(output_file, "%s:\n", d->name);
            }
            
            // Now write the array data
            if(elem_type->kind == TYPE_STRING) {
                // String array - write pointers to strings
                for(int i = 0; i < count; i++) {
                    fprintf(output_file, "\t.quad .S%d\n", string_labels[i]);
                }
                free(string_labels);
            } else {
                // Non-string array - write values directly
                temp = init;
                while(temp) {
                    struct expr *current = temp;
                    if(temp->kind == EXPR_ARG) {
                        current = temp->left;
                        temp = temp->right;
                    } else {
                        temp = NULL;
                    }
                    
                    if(current->kind == EXPR_INTEGER_LITERAL) {
                        fprintf(output_file, "\t.quad %d\n", current->literal_value);
                    } else if(current->kind == EXPR_BOOLEAN_LITERAL) {
                        fprintf(output_file, "\t.quad %d\n", current->literal_value ? 1 : 0);
                    } else if(current->kind == EXPR_CHAR_LITERAL) {
                        // Extract char value
                        int char_val = 0;
                        if(current->string_literal && strlen(current->string_literal) >= 3) {
                            if(current->string_literal[1] == '\\') {
                                switch(current->string_literal[2]) {
                                    case 'n': char_val = 10; break;
                                    case 't': char_val = 9; break;
                                    default: char_val = current->string_literal[2]; break;
                                }
                            } else {
                                char_val = current->string_literal[1];
                            }
                        }
                        fprintf(output_file, "\t.quad %d\n", char_val);
                    } else {
                        fprintf(output_file, "\t.quad 0\n");
                    }
                }
            }
        } else {
            // No initializer
            fprintf(output_file, ".globl %s\n", d->name);
            fprintf(output_file, "%s:\n", d->name);
            
            if(d->type->kind == TYPE_ARRAY && d->type->size) {
                int size = d->type->size->literal_value;
                fprintf(output_file, "\t.quad %d\n", size);  // Size header
                for(int i = 0; i < size; i++) {
                    fprintf(output_file, "\t.quad 0\n");
                }
            }
        }
        fprintf(output_file, "\n");
    }
    
    else {
        // Global variable
        fprintf(output_file, ".data\n");
        fprintf(output_file, ".globl %s\n", d->name);
        fprintf(output_file, "%s:\n", d->name);
        
        if(d->value) {
            fprintf(output_file, "\t.quad %d\n", d->value->literal_value);
        } else {
            fprintf(output_file, "\t.quad 0\n");
        }
        fprintf(output_file, "\n");
    }
    
    decl_codegen(d->next, output);
}
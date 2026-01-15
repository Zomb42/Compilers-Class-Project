//bminor.c
#include "encoder.h"
#include "token.h"
#include "decl.h"
#include "resolve.h"
#include "typecheck.h"
#include "codegen.h"
#include "scope.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int yyparse();
extern struct decl *parser_result;

int main(int argc, char *argv[]) {

    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Usage: %s [--encode|--scan|--parse|--print|--resolve|--typecheck|--codegen] <input> [<output>]\n", argv[0]);
        return 1;
    }
    
    if (strcmp(argv[1], "--encode") == 0) {
        // Handle encoding
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        char line[512];
        if (!fgets(line, sizeof(line), file)) {
            fprintf(stderr, "Error: Could not read from file\n");
            fclose(file);
            return 1;
        }
        fclose(file);
        
        // Remove newline if present
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        
        char decoded[256];
        char encoded[512];
        
        // Try to decode the string
        if (string_decode(line, decoded)) {
            // Success! Encode it back and print
            string_encode(decoded, encoded);
            printf("%s\n", encoded);
            return 0;
        } else {
            // Failed to decode
            fprintf(stderr, "Error: Invalid B-Minor string format\n");
            return 1;
        }
    } else if (strcmp(argv[1], "--scan") == 0) {
        // Handle scanning
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        token_t token;
        char processed_value[512];
        
        while ((token = yylex()) != 0 && token != TOKEN_EOF) {
            if (token == TOKEN_IDENTIFIER) {
                printf("TOKEN_IDENTIFIER %s\n", yytext);
            } else if (token == TOKEN_INTEGER_LITERAL) {
                long long value = convert_integer_literal(yytext);
                printf("TOKEN_INTEGER_LITERAL %lld\n", value);
            } else if (token == TOKEN_DOUBLE_LITERAL) {
                printf("TOKEN_DOUBLE_LITERAL %s\n", yytext);
            } else if (token == TOKEN_STRING_LITERAL) {
                if (process_string_literal(yytext, processed_value)) {
                    printf("TOKEN_STRING_LITERAL %s\n", processed_value);
                } else {
                    fprintf(stderr, "scan error: Invalid string literal\n");
                    fclose(file);
                    return 1;
                }
            } else if (token == TOKEN_CHAR_LITERAL) {
                if (process_char_literal(yytext, processed_value)) {
                    printf("TOKEN_CHAR_LITERAL %s\n", processed_value);
                } else {
                    fprintf(stderr, "scan error: Invalid character literal\n");
                    fclose(file);
                    return 1;
                }
            } else {
                printf("%s\n", token_string(token));
            }
        }
        
        fclose(file);
        return 0;
    } else if (strcmp(argv[1], "--parse") == 0) {
        // Handle parsing
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        // Call the parser
        if (yyparse() == 0) {
            printf("parse successful\n");
            fclose(file);
            return 0;
        } else {
            fclose(file);
            return 1;
        }
    } else if (strcmp(argv[1], "--print") == 0) {
        // Handle pretty-printing
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        // Call the parser to build AST
        if (yyparse() == 0) {
            // Pretty-print the AST
            decl_print(parser_result, 0);
            fclose(file);
            return 0;
        } else {
        // Parse error already printed by yyerror
            fclose(file);
            return 1;
        }
    } else if (strcmp(argv[1], "--resolve") == 0) {
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        if (yyparse() == 0) {
            scope_enter();
            decl_resolve(parser_result);
            
            if (resolve_error_count > 0) {
                fclose(file);
                return 1;
            }
            
            fclose(file);
            return 0;
        } else {
            fclose(file);
            return 1;
        }
    } else if (strcmp(argv[1], "--typecheck") == 0) {
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        if (yyparse() == 0) {
            scope_enter();
            decl_resolve(parser_result);
            decl_typecheck(parser_result);
            
            if (resolve_error_count > 0 || typecheck_error_count > 0) {
                fclose(file);
                return 1;
            }
            
            fclose(file);
            return 0;
        } else {
            fclose(file);
            return 1;
        }
    } else if (strcmp(argv[1], "--codegen") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Usage: %s --codegen <input.bminor> <output.s>\n", argv[0]);
            return 1;
        }
        
        FILE *file = fopen(argv[2], "r");
        if (!file) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[2]);
            return 1;
        }
        
        yyin = file;
        
        if (yyparse() == 0) {
            scope_enter();
            decl_resolve(parser_result);
            
            if (resolve_error_count > 0) {
                fclose(file);
                return 1;
            }
            
            decl_typecheck(parser_result);
            
            if (typecheck_error_count > 0) {
                fclose(file);
                return 1;
            }
            
            // Open output file for code generation
            FILE *output = fopen(argv[3], "w");
            if (!output) {
                fprintf(stderr, "Error: Could not open output file %s\n", argv[3]);
                fclose(file);
                return 1;
            }
            
            // Generate code
            decl_codegen(parser_result, output);
            
            fclose(output);
            fclose(file);
            return 0;
        } else {
            fclose(file);
            return 1;
        }
    } else {
        fprintf(stderr, "Error: Expected --encode, --scan, --parse, --print, --resolve, --typecheck, or --codegen option\n");
        return 1;
    }
}
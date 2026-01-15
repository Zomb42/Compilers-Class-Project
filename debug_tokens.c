// debug_tokens.c
// Compile: gcc -o debug_tokens debug_tokens.c scanner.c encoder.c -lfl
#include <stdio.h>
#include "token.h"

extern FILE* yyin;
extern int yylex();
extern char* yytext;

int main(int argc, char* argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file>\n", argv[0]);
        return 1;
    }
    
    yyin = fopen(argv[1], "r");
    if (!yyin) {
        fprintf(stderr, "Error: Cannot open file\n");
        return 1;
    }
    
    int token;
    while ((token = yylex()) != 0 && token != TOKEN_EOF) {
        printf("Token %d: %s (text: '%s')\n", token, token_string(token), yytext);
    }
    
    fclose(yyin);
    return 0;
}
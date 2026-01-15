#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "decl.h"

void decl_codegen(struct decl *d, FILE *output);

#endif
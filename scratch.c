#include "scratch.h"
#include <stdio.h>
#include <stdlib.h>

// Scratch register table - 13 registers for X86-64
static const char *scratch_register_names[] = {
    "%rbx",
    "%rcx", 
    "%rdx",
    "%rsi",
    "%rdi",
    "%r8",
    "%r9",
    "%r10",
    "%r11",
    "%r12",
    "%r13",
    "%r14",
    "%r15"
};

#define SCRATCH_REGISTER_COUNT 13

static int scratch_register_inuse[SCRATCH_REGISTER_COUNT] = {0};

int scratch_alloc() {
    for(int i = 0; i < SCRATCH_REGISTER_COUNT; i++) {
        if(!scratch_register_inuse[i]) {
            scratch_register_inuse[i] = 1;
            return i;
        }
    }
    fprintf(stderr, "error: out of registers\n");
    exit(1);
}

void scratch_free(int r) {
    if(r < 0 || r >= SCRATCH_REGISTER_COUNT) {
        fprintf(stderr, "error: invalid register number %d\n", r);
        exit(1);
    }
    scratch_register_inuse[r] = 0;
}

const char * scratch_name(int r) {
    if(r < 0 || r >= SCRATCH_REGISTER_COUNT) {
        fprintf(stderr, "error: invalid register number %d\n", r);
        exit(1);
    }
    return scratch_register_names[r];
}
#include "label.h"
#include <stdio.h>

static int label_counter = 0;

int label_create() {
    return label_counter++;
}

const char * label_name(int label) {
    static char buf[256];
    sprintf(buf, ".L%d", label);
    return buf;
}
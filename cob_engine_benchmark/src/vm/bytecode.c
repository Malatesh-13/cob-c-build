#include "vm.h"
#include <stdlib.h>

Bytecode *bc_new(void) {
    Bytecode *b = (Bytecode *)calloc(1, sizeof(Bytecode));
    b->capacity = 128;
    b->code = (uint8_t *)malloc(b->capacity);
    return b;
}

void bc_emit(Bytecode *bc, uint8_t byte) {
    if (bc->count >= bc->capacity) {
        bc->capacity *= 2;
        bc->code = (uint8_t *)realloc(bc->code, bc->capacity);
    }
    bc->code[bc->count++] = byte;
}

void bc_free(Bytecode *bc) {
    if (!bc) return;
    free(bc->code);
    free(bc);
}

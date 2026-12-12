#ifndef VM_H
#define VM_H
#include "ir.h"

typedef enum {
    OP_HALT = 0,
    OP_PUSH_INT,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_PRINT,
    OP_STORE_VAR,
    OP_LOAD_VAR
} Opcode;

typedef struct {
    uint8_t *code;
    size_t   count;
    size_t   capacity;
} Bytecode;

typedef struct {
    int64_t  stack[256];
    int      sp;
    int64_t  vars[64];
    uint8_t *ip;
    bool     running;
} VM;

Bytecode *bc_new(void);
void      bc_emit(Bytecode *bc, uint8_t byte);
void      bc_free(Bytecode *bc);

void      vm_init(VM *vm);
int       vm_run(VM *vm, Bytecode *code);
void      vm_gc_collect(VM *vm);

#endif

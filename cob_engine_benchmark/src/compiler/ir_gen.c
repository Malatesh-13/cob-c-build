#include <string.h>
#include "ir.h"
#include <stdlib.h>

IRModule *ir_module_new(void) {
    IRModule *m = (IRModule *)calloc(1, sizeof(IRModule));
    m->blocks = vec_new();
    m->next_reg = 1;
    return m;
}

IRBlock *ir_block_new(const char *name) {
    IRBlock *b = (IRBlock *)calloc(1, sizeof(IRBlock));
    strncpy(b->name, name, sizeof(b->name) - 1);
    b->insts = vec_new();
    return b;
}

void ir_emit(IRBlock *b, IROp op, int dst, int s1, int s2) {
    IRInst *i = (IRInst *)malloc(sizeof(IRInst));
    i->op = op;
    i->dst = dst;
    i->src1 = s1;
    i->src2 = s2;
    vec_push(b->insts, i);
}

void ir_dump(IRModule *m) {
    (void)m;
}

void ir_free(IRModule *m) {
    if (!m) return;
    vec_free(m->blocks);
    free(m);
}

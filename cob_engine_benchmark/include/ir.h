#ifndef IR_H
#define IR_H
#include "ast.h"

typedef enum {
    IR_NOP,
    IR_CONST,
    IR_LOAD,
    IR_STORE,
    IR_ADD,
    IR_SUB,
    IR_MUL,
    IR_DIV,
    IR_JUMP,
    IR_RET
} IROp;

typedef struct {
    IROp op;
    int  dst;
    int  src1;
    int  src2;
} IRInst;

typedef struct {
    char    name[32];
    Vector *insts;
} IRBlock;

typedef struct {
    Vector *blocks;
    int     next_reg;
} IRModule;

IRModule *ir_module_new(void);
IRBlock  *ir_block_new(const char *name);
void      ir_emit(IRBlock *b, IROp op, int dst, int s1, int s2);
void      ir_optimize(IRModule *m);
void      ir_dump(IRModule *m);
void      ir_free(IRModule *m);

#endif

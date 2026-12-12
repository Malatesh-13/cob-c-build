#include "vm.h"
#include <stdio.h>

int main(void) {
    log_info("Starting Benchmark Virtual Machine Runner...");
    VM vm;
    vm_init(&vm);
    Bytecode *bc = bc_new();
    bc_emit(bc, OP_PUSH_INT); bc_emit(bc, 15);
    bc_emit(bc, OP_PUSH_INT); bc_emit(bc, 27);
    bc_emit(bc, OP_ADD);
    bc_emit(bc, OP_PRINT);
    bc_emit(bc, OP_HALT);
    vm_run(&vm, bc);
    bc_free(bc);
    log_info("VM Runner executed successfully!");
    return 0;
}

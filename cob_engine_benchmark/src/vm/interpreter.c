#include "vm.h"
#include <stdio.h>

int vm_run(VM *vm, Bytecode *code) {
    vm->ip = code->code;
    vm->running = true;
    while (vm->running && (size_t)(vm->ip - code->code) < code->count) {
        uint8_t op = *vm->ip++;
        switch (op) {
            case OP_HALT:
                vm->running = false;
                break;
            case OP_PUSH_INT: {
                int64_t v = (int64_t)(*vm->ip++);
                vm->stack[vm->sp++] = v;
                break;
            }
            case OP_ADD: {
                int64_t b = vm->stack[--vm->sp];
                int64_t a = vm->stack[--vm->sp];
                vm->stack[vm->sp++] = a + b;
                break;
            }
            case OP_PRINT: {
                int64_t v = vm->stack[--vm->sp];
                printf("[VM-OUT] %ld\n", (long)v);
                break;
            }
            default:
                vm->running = false;
                break;
        }
    }
    return 0;
}

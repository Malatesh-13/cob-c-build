#include "vm.h"

void vm_init(VM *vm) {
    vm->sp = 0;
    vm->running = false;
    for (int i = 0; i < 64; ++i) vm->vars[i] = 0;
}

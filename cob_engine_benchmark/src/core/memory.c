#include "core.h"
#include <stdlib.h>

void *core_alloc(size_t size) { return calloc(1, size ? size : 1); }
void  core_free(void *ptr)    { free(ptr); }

#include "core.h"
#include <stdlib.h>

Arena arena_create(size_t cap) {
    Arena a;
    a.buffer = (char *)malloc(cap);
    a.capacity = cap;
    a.offset = 0;
    return a;
}

void *arena_alloc(Arena *a, size_t size) {
    size_t aligned = (size + 7) & ~7;
    if (a->offset + aligned > a->capacity) return NULL;
    void *ptr = a->buffer + a->offset;
    a->offset += aligned;
    return ptr;
}

void arena_reset(Arena *a)   { if (a) a->offset = 0; }
void arena_destroy(Arena *a) { if (a && a->buffer) { free(a->buffer); a->buffer = NULL; } }

#include "ds.h"
#include <stdlib.h>

Vector *vec_new(void) {
    Vector *v = (Vector *)calloc(1, sizeof(Vector));
    v->capacity = 16;
    v->items = (void **)malloc(sizeof(void *) * v->capacity);
    return v;
}

void vec_push(Vector *v, void *item) {
    if (v->count >= v->capacity) {
        v->capacity *= 2;
        v->items = (void **)realloc(v->items, sizeof(void *) * v->capacity);
    }
    v->items[v->count++] = item;
}

void *vec_get(Vector *v, size_t idx) {
    return idx < v->count ? v->items[idx] : NULL;
}

void vec_free(Vector *v) {
    if (!v) return;
    free(v->items);
    free(v);
}

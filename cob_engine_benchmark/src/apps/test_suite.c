#include "core.h"
#include "ds.h"
#include "vm.h"
#include <stdio.h>
#include <assert.h>

int main(void) {
    log_info("Running Comprehensive Test Suite...");
    Arena a = arena_create(1024);
    void *p = arena_alloc(&a, 64);
    assert(p != NULL);
    arena_destroy(&a);

    Vector *v = vec_new();
    vec_push(v, (void *)123);
    assert(vec_get(v, 0) == (void *)123);
    vec_free(v);

    BitSet *bs = bitset_new(100);
    bitset_set(bs, 42);
    assert(bitset_test(bs, 42));
    assert(!bitset_test(bs, 43));
    bitset_free(bs);

    log_info("ALL TESTS PASSED SUCCESSFULLY! (100% assertions green)");
    return 0;
}

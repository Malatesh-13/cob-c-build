#include "ds.h"
#include <stdlib.h>

BitSet *bitset_new(size_t num_bits) {
    BitSet *b = (BitSet *)calloc(1, sizeof(BitSet));
    b->num_bits = num_bits;
    size_t words = (num_bits + 63) / 64;
    b->words = (uint64_t *)calloc(words, sizeof(uint64_t));
    return b;
}

void bitset_set(BitSet *b, size_t bit) {
    if (bit < b->num_bits)
        b->words[bit / 64] |= ((uint64_t)1 << (bit % 64));
}

bool bitset_test(BitSet *b, size_t bit) {
    if (bit >= b->num_bits) return false;
    return (b->words[bit / 64] & ((uint64_t)1 << (bit % 64))) != 0;
}

void bitset_free(BitSet *b) {
    if (!b) return;
    free(b->words);
    free(b);
}

#ifndef DS_H
#define DS_H
#include "core.h"

typedef struct {
    void **items;
    size_t count;
    size_t capacity;
} Vector;

Vector *vec_new(void);
void    vec_push(Vector *v, void *item);
void   *vec_get(Vector *v, size_t idx);
void    vec_free(Vector *v);

typedef struct HashMapEntry {
    char *key;
    void *val;
    struct HashMapEntry *next;
} HashMapEntry;

typedef struct {
    HashMapEntry **buckets;
    size_t capacity;
    size_t count;
} HashMap;

HashMap *map_new(size_t cap);
void     map_set(HashMap *m, const char *key, void *val);
void    *map_get(HashMap *m, const char *key);
void     map_free(HashMap *m);

typedef struct {
    uint64_t *words;
    size_t    num_bits;
} BitSet;

BitSet *bitset_new(size_t num_bits);
void    bitset_set(BitSet *b, size_t bit);
bool    bitset_test(BitSet *b, size_t bit);
void    bitset_free(BitSet *b);

#endif

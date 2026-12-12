#include "ds.h"
#include <stdlib.h>
#include <string.h>

static size_t hash_str(const char *s) {
    size_t h = 5381;
    for (const char *p = s; *p; ++p)
        h = ((h << 5) + h) + (unsigned char)*p;
    return h;
}

HashMap *map_new(size_t cap) {
    HashMap *m = (HashMap *)calloc(1, sizeof(HashMap));
    m->capacity = cap ? cap : 64;
    m->buckets = (HashMapEntry **)calloc(m->capacity, sizeof(HashMapEntry *));
    return m;
}

void map_set(HashMap *m, const char *key, void *val) {
    size_t idx = hash_str(key) % m->capacity;
    HashMapEntry *e = m->buckets[idx];
    while (e) {
        if (strcmp(e->key, key) == 0) { e->val = val; return; }
        e = e->next;
    }
    HashMapEntry *ne = (HashMapEntry *)malloc(sizeof(HashMapEntry));
    ne->key = core_strdup(key);
    ne->val = val;
    ne->next = m->buckets[idx];
    m->buckets[idx] = ne;
    m->count++;
}

void *map_get(HashMap *m, const char *key) {
    size_t idx = hash_str(key) % m->capacity;
    HashMapEntry *e = m->buckets[idx];
    while (e) {
        if (strcmp(e->key, key) == 0) return e->val;
        e = e->next;
    }
    return NULL;
}

void map_free(HashMap *m) {
    if (!m) return;
    for (size_t i = 0; i < m->capacity; ++i) {
        HashMapEntry *e = m->buckets[i];
        while (e) {
            HashMapEntry *nxt = e->next;
            free(e->key);
            free(e);
            e = nxt;
        }
    }
    free(m->buckets);
    free(m);
}

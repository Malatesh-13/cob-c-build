#include "core.h"
#include <stdlib.h>

struct ThreadPool {
    int num_workers;
};

ThreadPool *pool_create(int threads) {
    ThreadPool *p = (ThreadPool *)calloc(1, sizeof(ThreadPool));
    if (p) p->num_workers = threads;
    return p;
}

void pool_wait(ThreadPool *p)    { (void)p; }
void pool_destroy(ThreadPool *p) { free(p); }

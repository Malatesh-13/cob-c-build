#ifndef CORE_H
#define CORE_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

void *core_alloc(size_t size);
void  core_free(void *ptr);

typedef struct {
    char  *buffer;
    size_t capacity;
    size_t offset;
} Arena;

Arena  arena_create(size_t cap);
void  *arena_alloc(Arena *a, size_t size);
void   arena_reset(Arena *a);
void   arena_destroy(Arena *a);

char  *core_strdup(const char *s);
size_t core_strlen(const char *s);

void   log_info(const char *fmt, ...);
void   log_warn(const char *fmt, ...);
void   log_error(const char *fmt, ...);

typedef struct ThreadPool ThreadPool;
ThreadPool *pool_create(int threads);
void        pool_wait(ThreadPool *p);
void        pool_destroy(ThreadPool *p);

#endif

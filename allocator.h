#ifndef _ALLOCATOR_H_
#define _ALLOCATOR_H_

#include <stdlib.h>
#include <assert.h>

typedef enum {
    Allocation_Mode_Alloc,
    Allocation_Mode_Free,
    Allocation_Mode_Free_All,
    Allocation_Mode_Realloc,
} Allocation_Mode;

// TODO: Add alignment
// TODO: Add returning error instead of just NULL
typedef void *(*Allocator_Proc)(void *data, void *ptr, size_t size, Allocation_Mode mode);

typedef struct {
    void *data;
    Allocator_Proc proc;
} Allocator;

void *allocator_alloc(Allocator allocator, size_t size);
void allocator_free(Allocator allocator, void *ptr);
void *allocator_realloc(Allocator allocator, void *ptr, size_t size);
void allocator_free_all(Allocator allocator);

Allocator allocator_default();

typedef struct {
    void *base;
    size_t allocated;
    size_t count;
} Arena_Allocator;

void allocator_arena_init(Arena_Allocator *arena, void *buffer, size_t buffer_size);
Allocator allocator_arena(Arena_Allocator *arena);


#ifdef ALLOCATOR_IMPLEMENTATION
#undef ALLOCATOR_IMPLEMENTATION

#include "src/allocator.c"

#endif // ALLOCATOR_IMPLEMENTATION

#endif // _ALLOCATOR_H_

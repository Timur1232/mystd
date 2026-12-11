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


void *allocator_alloc(Allocator allocator, size_t size)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = allocator_default().proc;
    return allocator.proc(allocator.data, NULL, size, Allocation_Mode_Alloc);
}


void allocator_free(Allocator allocator, void *ptr)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = allocator_default().proc;
    allocator.proc(allocator.data, ptr, 0, Allocation_Mode_Free);
}


void *allocator_realloc(Allocator allocator, void *ptr, size_t size)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = allocator_default().proc;
    return allocator.proc(allocator.data, ptr, size, Allocation_Mode_Realloc);
}


void allocator_free_all(Allocator allocator)
{
    if (!allocator.proc) return;
    allocator.proc(allocator.data, NULL, 0, Allocation_Mode_Free_All);
}


void *_default_allocator_proc(void *data, void *ptr, size_t size, Allocation_Mode mode)
{
    switch (mode) {
    case Allocation_Mode_Alloc:
        return malloc(size);
    case Allocation_Mode_Free:
        free(ptr);
    case Allocation_Mode_Realloc:
        return realloc(ptr, size);
    case Allocation_Mode_Free_All:
        return NULL;
    }
    return NULL;
}


Allocator allocator_default()
{
    return (Allocator){
        .data = NULL,
        .proc = _default_allocator_proc,
    };
}


void allocator_arena_init(Arena_Allocator *arena, void *buffer, size_t size)
{
    arena->allocated = size;
    arena->base = buffer;
    arena->count = 0;
}


void *_arena_allocator_proc(void *data, void *ptr, size_t size, Allocation_Mode mode)
{
    Arena_Allocator *arena = (Arena_Allocator*)data;
    switch (mode) {
    case Allocation_Mode_Alloc:
        void *memory = arena->base + arena->count;
        arena->count += size;
        assert(arena->count <= arena->allocated && "Not enough memory in arena");
        return memory;
    case Allocation_Mode_Free:
        return NULL;
    case Allocation_Mode_Realloc:
        return NULL;
    case Allocation_Mode_Free_All:
        arena->count = 0;
    }
    return NULL;
}


Allocator allocator_arena(Arena_Allocator *arena)
{
    return (Allocator){
        .data = arena,
        .proc = _arena_allocator_proc,
    };
}


#endif // ALLOCATOR_IMPLEMENTATION

#endif // _ALLOCATOR_H_

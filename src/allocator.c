#ifndef _ALLOCATOR_C_
#define _ALLOCATOR_C_

#include "../allocator.h"

void *_default_allocator_proc(void *data, void *ptr, size_t size, Allocation_Mode mode)
{
    (void)data;
    switch (mode) {
        case Allocation_Mode_Alloc: {
            return malloc(size);
        } break;
        case Allocation_Mode_Free: {
            free(ptr);
        } break;
        case Allocation_Mode_Realloc: {
            return realloc(ptr, size);
        } break;
        case Allocation_Mode_Free_All: {
            return NULL;
        } break;
        default: break;
    }
    return NULL;
}


void *allocator_alloc(Allocator allocator, size_t size)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    return proc(allocator.data, NULL, size, Allocation_Mode_Alloc);
}


void allocator_free(Allocator allocator, void *ptr)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    proc(allocator.data, ptr, 0, Allocation_Mode_Free);
}


void *allocator_realloc(Allocator allocator, void *ptr, size_t size)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    return proc(allocator.data, ptr, size, Allocation_Mode_Realloc);
}


void allocator_free_all(Allocator allocator)
{
    if (!allocator.proc) return;
    allocator.proc(allocator.data, NULL, 0, Allocation_Mode_Free_All);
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
    (void)ptr;
    Arena_Allocator *arena = (Arena_Allocator*)data;
    switch (mode) {
        case Allocation_Mode_Alloc: {
            void *memory = arena->base + arena->count;
            arena->count += size;
            assert(arena->count <= arena->allocated && "Not enough memory in arena");
            return memory;
        } break;
        case Allocation_Mode_Free: {
            return NULL;
        } break;
        case Allocation_Mode_Realloc: {
            return NULL;
        } break;
        case Allocation_Mode_Free_All: {
            arena->count = 0;
        } break;
        default: break;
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


#endif // _ALLOCATOR_C_

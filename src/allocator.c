#ifndef _ALLOCATOR_C_
#define _ALLOCATOR_C_

#include <string.h>
#include <stdio.h>

#include "../allocator.h"
#include "../ints.h"

Allocator_Error _default_allocator_proc(void *data, void *ptr, usize size, Allocation_Mode mode, Location loc)
{
    (void)loc;
    (void)data;
    void **dst = ptr;
    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            if (ptr == NULL) return Allocator_Error_Invalid_Pointer;
            *dst = malloc(size);
            if (*dst == NULL) {
                return Allocator_Error_Out_Of_Memory;
            }
            if (mode == Allocation_Mode_Alloc) memset(*dst, 0, size);
        } break;

        case Allocation_Mode_Free: {
            if (ptr == NULL || *dst == NULL) return Allocator_Error_Invalid_Pointer;
            free(ptr);
        } break;

        case Allocation_Mode_Realloc: {
            if (ptr == NULL) return Allocator_Error_Invalid_Pointer;
            void *new_memory = realloc(*dst, size);
            if (new_memory == NULL) {
                return Allocator_Error_Out_Of_Memory;
            } else {
                *dst = new_memory;
            }
        } break;

        case Allocation_Mode_Free_All: {
            return Allocator_Error_Mode_Not_Supported;
        } break;

        default: {
            return Allocator_Error_Mode_Not_Supported;
        } break;
    }
    return Allocator_Error_None;
}


Allocator_Error allocator_alloc_opt(Allocator allocator, usize size, void *ptr, Allocator_Opt opt, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    Allocation_Mode mode = Allocation_Mode_Alloc;
    if (opt.non_zeroed) mode = Allocation_Mode_Alloc_Non_Zeroed;
    return proc(allocator.data, ptr, size, mode, loc);
}


Allocator_Error allocator_free_loc(Allocator allocator, void *ptr, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    return proc(allocator.data, ptr, 0, Allocation_Mode_Free, loc);
}


Allocator_Error allocator_realloc_loc(Allocator allocator, void *ptr, usize size, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    return proc(allocator.data, ptr, size, Allocation_Mode_Realloc, loc);
}


Allocator_Error allocator_free_all_loc(Allocator allocator, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = _default_allocator_proc;
    return allocator.proc(allocator.data, NULL, 0, Allocation_Mode_Free_All, loc);
}


Allocator allocator_default()
{
    return (Allocator){
        .data = NULL,
        .proc = _default_allocator_proc,
    };
}


void allocator_arena_init(Arena_Allocator *arena, void *buffer, usize size)
{
    arena->allocated = size;
    memset(buffer, 0, size);
    arena->base = buffer;
    arena->count = 0;
}


Allocator_Error _arena_allocator_proc(void *data, void *ptr, usize size, Allocation_Mode mode, Location loc)
{
    (void)loc;
    void **dst = ptr;
    Arena_Allocator *arena = (Arena_Allocator*)data;
    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            if (arena->count + size > arena->allocated) {
                return Allocator_Error_Out_Of_Memory;
            }
            *dst = arena->base + arena->count;
            arena->count += size;
        } break;

        case Allocation_Mode_Realloc: {
            return Allocator_Error_Mode_Not_Supported;
        } break;

        case Allocation_Mode_Free: {
            return Allocator_Error_Mode_Not_Supported;
        } break;

        case Allocation_Mode_Free_All: {
            arena->count = 0;
        } break;

        default: break;
    }
    return Allocator_Error_None;
}


Allocator allocator_arena(Arena_Allocator *arena)
{
    return (Allocator){
        .data = arena,
        .proc = _arena_allocator_proc,
    };
}


void testing_append_invalid_command(Testing_Allocator *t, void *memory, usize size, Allocation_Mode mode, Allocator_Error err, Invalid_Command_Type type, Location loc)
{
    Allocator allocator = allocator_default();
    Invalid_Command *ic;
    assert(allocator_alloc(allocator, sizeof(Single_Allocation), &ic) == Allocator_Error_None);

    ic->mode = mode;
    ic->type = type;
    ic->ptr = memory;
    ic->size = size;
    ic->err = err;
    ic->loc = loc;
    ic->next = NULL;

    t->invalid_count += 1;

    if (t->invalid_head == NULL) {
        t->invalid_head = ic;
    } else {
        Invalid_Command *it = t->invalid_head;
        while (it->next != NULL) it = it->next;
        it->next = ic;
    }
}


void testing_append_allocation(Testing_Allocator *t, void *ptr, usize size, Allocation_Mode mode, Location loc)
{
    Allocator allocator = allocator_default();
    Single_Allocation *a;
    assert(allocator_alloc(allocator, sizeof(Single_Allocation), &a) == Allocator_Error_None);

    a->ptr = ptr;
    a->size = size;
    a->mode = mode;
    a->loc = loc;
    a->next = NULL;

    t->allocated += size;
    t->allocation_count += 1;

    if (t->allocations_head == NULL) {
        t->allocations_head = a;
    } else {
        Single_Allocation *it = t->allocations_head;
        while (it->next != NULL) it = it->next;
        it->next = a;
    }
}


// TODO: Make separate procedure for reallocations
void testing_free_allocation(Testing_Allocator *t, void *memory, usize size, Allocation_Mode mode, Allocator_Error err, Location loc)
{
    if (memory == NULL) {
        testing_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Freeing_Null, loc);
        return;
    }

    Single_Allocation *it = t->allocations_head;
    // We need to search for allocated memory, because, if memory was freed and then immediately allocated, it can have the same pointer given by allocator
    while (it && !(it->ptr == memory && it->status == Single_Allocation_Status_Allocated)) it = it->next;

    if (!it || it->status == Single_Allocation_Status_Freed) {
        testing_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Freeing_Freed, loc);
        return;
    }
    it->status = Single_Allocation_Status_Freed;

    t->freed += it->size;
    t->free_count += 1;
}


void testing_realloc(Testing_Allocator *t, void *old_memory, void *new_memory, usize size, Allocation_Mode mode, Allocator_Error err, Location loc)
{
    testing_append_allocation(t, new_memory, size, mode, loc);
    if (old_memory == NULL) return;

    Single_Allocation *it = t->allocations_head;
    // Same as in testing_free_allocation
    while (it && !(it->ptr == old_memory && it->status == Single_Allocation_Status_Allocated)) it = it->next;

    if (!it) {
        testing_append_invalid_command(t, old_memory, size, mode, err, Invalid_Command_Type_Realloc_Non_Existing, loc);
        return;
    }
    it->status = Single_Allocation_Status_Reallocated;

    t->freed += it->size;
    t->free_count += 1;
}


void testing_free_all_allocations(Testing_Allocator *t)
{
    Single_Allocation *it = t->allocations_head;
    while (it) {
        if (it->status == Single_Allocation_Status_Allocated) {
            t->free_count += 1;
            it->status = Single_Allocation_Status_Freed;
        }
        it = it->next;
    }
}


Allocator_Error _testing_allocator_proc(void *data, void *ptr, usize size, Allocation_Mode mode, Location loc)
{
    Testing_Allocator *t = (Testing_Allocator*)data;
    if (t->tested_allocator.proc == NULL) t->tested_allocator = allocator_default();

    Allocator_Error err = Allocator_Error_None;
    void **dst = ptr;

    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            b8 non_zeroed = mode == Allocation_Mode_Alloc_Non_Zeroed;
            err = allocator_alloc_loc(t->tested_allocator, size, ptr, loc, .non_zeroed = non_zeroed);
            if (err != Allocator_Error_None) {
                void *memory = NULL;
                if (err != Allocator_Error_Invalid_Pointer) memory = *dst;
                testing_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                testing_append_allocation(t, *dst, size, mode, loc);
            }
        } break;

        case Allocation_Mode_Free: {
            err = allocator_free_loc(t->tested_allocator, ptr, loc);
            if (err != Allocator_Error_None) {
                testing_append_invalid_command(t, ptr, size, mode, err, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                testing_free_allocation(t, ptr, size, mode, err, loc);
            }
        } break;

        case Allocation_Mode_Realloc: {
            void **dst = ptr;
            void *old = NULL;
            if (dst != NULL) old = *dst;
            err = allocator_realloc_loc(t->tested_allocator, ptr, size, loc);
            if (err != Allocator_Error_None) {
                void *memory = NULL;
                if (err != Allocator_Error_Invalid_Pointer) memory = *dst;
                testing_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                testing_realloc(t, old, *dst, size, mode, err, loc);
            }
        } break;

        case Allocation_Mode_Free_All: {
            err = allocator_free_all_loc(t->tested_allocator, loc);
            if (err != Allocator_Error_None) {
                testing_append_invalid_command(t, ptr, size, mode, err, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                testing_free_all_allocations(t);
            }
        } break;

        default: break;
    }

    return err;
}


b8 allocator_testing_print_results(Testing_Allocator *t, FILE *file, b8 print_all)
{
    b8 ok = true;
    assert(t->freed <= t->allocated && "Something gone horribly wrong.");

    fprintf(file, "\n== TESTING ALLOCATOR RESULTS ==\n\n");
    fprintf(file, "Allocation count: %d\n", t->allocation_count);
    fprintf(file, "Free count:       %d\n", t->free_count);
    fprintf(file, "Allocated memory: %lu B\n", t->allocated);
    fprintf(file, "Freed memory:     %lu B\n", t->freed);
    if (t->allocated != t->freed) {
        fprintf(file, "Leaked memory:    %lu B\n", t->allocated - t->freed);
    }
    fprintf(file, "Invalid commands: %d\n", t->invalid_count);
    fprintf(file, "\n");

    if (t->allocated != t->freed) {
        ok = false;
        fprintf(file, "WARNING: MEMORY LEAKS! Allocated more memory than freed!\n");
        Single_Allocation *it = t->allocations_head;
        int i = 1;
        while (it) {
            if (it->status == Single_Allocation_Status_Allocated) {
                fprintf(file, "  %d) "LOC_FMT": mode = %s, ptr = %p, size = %lu\n", i, LOC_ARG(it->loc), allocator_mode_str(it->mode), it->ptr, it->size);
                // fprintf(file, "      Str: %.*s\n", (int)it->size, (char*)it->memory);
                i += 1;
            }
            it = it->next;
        }
        fprintf(file, "\n");
    }


    if (t->invalid_count > 0) {
        ok = false;
        fprintf(file, "ERROR: INVALID ALLOCATOR COMMANDS!\n");
        Invalid_Command *it = t->invalid_head;
        int i = 1;
        while (it) {
            fprintf(file, "  %d) "LOC_FMT": type = %s, mode = %s, ptr = %p, size = %lu, err = %s\n", i, LOC_ARG(it->loc), invalid_command_type_str(it->type), allocator_mode_str(it->mode), it->ptr, it->size, allocator_error_str(it->err));
            i += 1;
            it = it->next;
        }
        fprintf(file, "\n");
    }


    if (print_all) {
        fprintf(file, "Allocations:\n");
        Single_Allocation *it = t->allocations_head;
        int i = 1;
        while (it) {
            fprintf(file, "  %d) "LOC_FMT": mode = %s, status = %s, ptr = %p, size = %lu\n", i, LOC_ARG(it->loc), allocator_mode_str(it->mode), single_allocation_status_str(it->status), it->ptr, it->size);
            i += 1;
            it = it->next;
        }
        fprintf(file, "\n");
    }


    if (ok) {
        fprintf(file, "ALL OK!\n\n");
    } else {
        fprintf(file, "NOT OK!\n\n");
    }

    return ok;
}


void allocator_testing_init(Testing_Allocator *testing, Allocator tested_allocator)
{
    testing->tested_allocator = tested_allocator;
}


Allocator allocator_testing(Testing_Allocator *testing)
{
    return (Allocator) {
        .data = testing,
        .proc = _testing_allocator_proc,
    };
}


void allocator_testing_destroy(Testing_Allocator *testing)
{
    Allocator allocator = allocator_default();

    Single_Allocation *ait = testing->allocations_head;
    Single_Allocation *ait_next = NULL;
    while (ait) {
        ait_next = ait->next;
        assert(allocator_free(allocator, ait) == Allocator_Error_None);
        ait = ait_next;
    }

    Invalid_Command *iit = testing->invalid_head;
    Invalid_Command *iit_next = NULL;
    while (iit) {
        iit_next = iit->next;
        assert(allocator_free(allocator, iit) == Allocator_Error_None);
        iit = iit_next;
    }
}


const char *allocator_mode_str(Allocation_Mode mode)
{
    switch (mode) {
        case Allocation_Mode_Alloc:            return "Alloc";
        case Allocation_Mode_Alloc_Non_Zeroed: return "Alloc_Non_Zeroed";
        case Allocation_Mode_Free:             return "Free";
        case Allocation_Mode_Free_All:         return "Free_All";
        case Allocation_Mode_Realloc:          return "Realloc";
    }
    return "UNKNOWN";
}


const char *allocator_error_str(Allocator_Error err)
{
    switch (err) {
        case Allocator_Error_None:               return "None";
        case Allocator_Error_Out_Of_Memory:      return "Out_Of_Memory";
        case Allocator_Error_Invalid_Pointer:    return "Invalid_Pointer";
        case Allocator_Error_Mode_Not_Supported: return "Mode_Not_Supported";
    }
    return "UNKNOWN";
}


const char *single_allocation_status_str(Single_Allocation_Status status)
{
    switch (status) {
        case Single_Allocation_Status_Allocated:   return "Allocated";
        case Single_Allocation_Status_Reallocated: return "Reallocated";
        case Single_Allocation_Status_Freed:       return "Freed";
    }
    return "UNKNOWN";
}


const char *invalid_command_type_str(Invalid_Command_Type type)
{
    switch (type) {
        case Invalid_Command_Type_Freeing_Null:         return "Freeing_Null";
        case Invalid_Command_Type_Freeing_Freed:        return "Freeing_Freed";
        case Invalid_Command_Type_Realloc_Non_Existing: return "Realloc_Non_Existing";
        case Invalid_Command_Type_Allocator_Error:      return "Allocator_Error";
    }
    return "UNKNOWN";
}


#endif // _ALLOCATOR_C_

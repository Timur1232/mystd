#include "allocator.h"

#include <string.h>
#include <stdio.h>

#include "ints.h"
#include "bits.h"

// ====================[Utils]==================== //


static void conditional_mem_zero(void *data, usize n)
{
    if (n == 0) return;

    usize n_words = n / sizeof(uintptr);
    usize n_bytes = sizeof(uintptr) + n_words - n;
    uintptr *p_words = data;
    byte *p_bytes = data + sizeof(uintptr) + n_words;

    for (usize i = 0; i < n_words; i++) {
        if (p_words[i] != 0) {
            p_words[i] = 0;
        }
    }
    for (usize i = 0; i < n_bytes; i++) {
        if (p_bytes[i] != 0) {
            p_bytes[i] = 0;
        }
    }
}


// ====================[Default Allocator]==================== //


static void *heap_aligned_alloc(usize size, usize alignment, void *old_memory, usize old_size, Allocator_Error *err, b8 zeroed)
{
    // alignment = 8
    // size = 5
    // aligned_size = 5 + 8 - 1 + 8 = 20
    // |...@@@@@|pppppppp|aaaaa@@.|
    //              ^
    usize a = alignment > sizeof(void*) ? alignment : sizeof(void*);
    usize aligned_size = size + a - 1 + sizeof(void*);

    void *allocated_memory = NULL;

    b8 force_copy = old_memory != NULL && alignment > sizeof(void*);
    if (old_memory != NULL && !force_copy) {
        void *old_real_ptr = ((void**)old_memory)[-1];
        allocated_memory = realloc(old_real_ptr, aligned_size);
    } else {
        if (zeroed) {
            allocated_memory = calloc(1, aligned_size);
        } else {
            allocated_memory = malloc(aligned_size);
        }
    }

    if (allocated_memory == NULL) {
        if (err) *err = Allocator_Error_Out_Of_Memory;
        return NULL;
    }

    void *aligned_memory = allocated_memory + (a - (uintptr)allocated_memory % a);
    ((void**)aligned_memory)[-1] = allocated_memory;

    if (force_copy) {
        usize min_size = size < old_size ? size : old_size;
        if (aligned_memory != old_memory && min_size > 0) {
            memcpy(aligned_memory, old_memory, min_size);
        }
        free(old_memory);
    }

    return aligned_memory;
}


static void *heap_allocator_proc(void *allocator_data,
                                 Allocation_Mode mode,
                                 usize size, usize alignment,
                                 void *old_memory, usize old_size,
                                 Allocator_Error *err, Location loc)
{
    (void)loc;
    (void)allocator_data;

    if (err) *err = Allocator_Error_None;

    b8 zeroed = (mode == Allocation_Mode_Alloc || mode == Allocation_Mode_Resize);

    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            return heap_aligned_alloc(size, alignment, NULL, 0, err, zeroed);
        } break;

        case Allocation_Mode_Free: {
            if (old_memory == NULL) {
                if (err) *err = Allocator_Error_Invalid_Pointer;
                return NULL;
            }
            void *aligned_memory = ((void**)old_memory)[-1];
            if (aligned_memory == NULL) {
                if (err) *err = Allocator_Error_Invalid_Pointer;
                return NULL;
            }
            free(aligned_memory);
            return NULL;
        } break;

        case Allocation_Mode_Resize_Non_Zeroed:
        case Allocation_Mode_Resize: {
            if (old_memory == NULL) {
                return heap_aligned_alloc(size, alignment, NULL, old_size, err, zeroed);
            }

            void *new_memory = heap_aligned_alloc(size, alignment, old_memory, old_size, err, zeroed);
            if (new_memory == NULL) {
                return NULL;
            }

            if (zeroed && size > old_size) {
                void *new_region = new_memory + old_size;
                conditional_mem_zero(new_region, size - old_size);
            }

            return new_memory;
        } break;

        case Allocation_Mode_Free_All: {
            if (err) *err = Allocator_Error_Mode_Not_Supported;
            return NULL;
        } break;

        default: {
            if (err) *err = Allocator_Error_Mode_Not_Supported;
            return NULL;
        } break;
    }

    return NULL;
}


Allocator allocator_default()
{
    return (Allocator){
        .allocator_data = NULL,
        .proc = heap_allocator_proc,
    };
}


// ====================[Allocator Interface]==================== //


void *allocator_alloc_opt(Allocator allocator, usize size, Location loc, Allocator_Opt opt)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = heap_allocator_proc;
    Allocation_Mode mode = Allocation_Mode_Alloc;
    if (opt.non_zeroed) mode = Allocation_Mode_Alloc_Non_Zeroed;
    usize alignment = opt.alignment == 0 ? 1 : opt.alignment;
    MY_ASSERT_LOC(is_power_of_two_uintptr(alignment), loc);
    return proc(allocator.allocator_data, mode, size, alignment, NULL, 0, opt.err, loc);
}


Allocator_Error allocator_free_loc(Allocator allocator, void *ptr, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = heap_allocator_proc;
    Allocator_Error err = Allocator_Error_None;
    proc(allocator.allocator_data, Allocation_Mode_Free, 0, 0, ptr, 0, &err, loc);
    return err;
}


void *allocator_resize_opt(Allocator allocator, void *ptr, usize new_size, usize old_size, Location loc, Allocator_Opt opt)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = heap_allocator_proc;
    Allocation_Mode mode = Allocation_Mode_Resize;
    if (opt.non_zeroed) mode = Allocation_Mode_Resize_Non_Zeroed;
    usize alignment = opt.alignment == 0 ? 1 : opt.alignment;
    MY_ASSERT_LOC(is_power_of_two_uintptr(alignment), loc);
    return proc(allocator.allocator_data, mode, new_size, alignment, ptr, old_size, opt.err, loc);
}


Allocator_Error allocator_free_all_loc(Allocator allocator, Location loc)
{
    Allocator_Proc proc = allocator.proc;
    if (!proc) proc = heap_allocator_proc;
    Allocator_Error err = Allocator_Error_None;
    proc(allocator.allocator_data, Allocation_Mode_Free_All, 0, 0, NULL, 0, &err, loc);
    return err;
}


// ====================[Arena Allocator]==================== //


Memory_Block *allocator_memory_block_new(usize reserved, Allocator block_allocator, Allocator_Error *err, Location loc)
{
    MY_ASSERT_LOC(block_allocator.proc != NULL, loc);

    if (err) *err = Allocator_Error_None;

    Allocator_Error err1;
    Memory_Block *block = allocator_alloc_loc(block_allocator, sizeof(Memory_Block) + reserved, loc, .err = &err1);
    *block = (Memory_Block){0};

    if (err1 != Allocator_Error_None) {
        if (err) *err = err1;
        return NULL;
    }

    block->base = (void*)((uintptr)block + (uintptr)sizeof(Memory_Block));
    block->capacity = reserved;
    return block;
}


Allocator_Error allocator_arena_init(Arena_Allocator *arena, Allocator block_allocator, usize minimum_block_reserved, Location loc)
{
    *arena = (Arena_Allocator){0};
    Allocator_Error err;
    arena->current_block = allocator_memory_block_new(minimum_block_reserved, block_allocator, &err, loc);
    if (err != Allocator_Error_None) return err;
    arena->block_allocator = block_allocator;
    arena->minimum_block_size = minimum_block_reserved;
    return Allocator_Error_None;
}


Allocator_Error allocator_arena_buffer_init(Arena_Allocator *arena, void *buffer, usize buffer_size)
{
    *arena = (Arena_Allocator){0};
    if (buffer_size <= sizeof(Memory_Block)) {
        return Allocator_Error_Out_Of_Memory;
    }
    arena->current_block = (Memory_Block*)buffer;
    arena->current_block->base = (void*)((uintptr)buffer + (uintptr)sizeof(Memory_Block));
    arena->current_block->capacity = buffer_size - sizeof(Memory_Block);
    return Allocator_Error_None;
}


void allocator_arena_free_to_last_block(Arena_Allocator *arena, Location loc)
{
    while (arena->current_block && arena->current_block->prev) {
        Memory_Block *prev = arena->current_block->prev;
        allocator_free_loc(arena->block_allocator, arena->current_block, loc);
        arena->current_block = prev;
    }
    arena->current_block->used = 0;
    arena->total_used = 0;
    arena->total_capacity = arena->current_block->capacity;
}


void allocator_arena_destroy(Arena_Allocator *arena, Location loc)
{
    MY_ASSERT_LOC(arena->block_allocator.proc != NULL, loc);
    allocator_arena_free_to_last_block(arena, loc);
    allocator_free_loc(arena->block_allocator, arena->current_block, loc);
    arena->total_capacity = 0;
    arena->total_used = 0;
    arena->current_block = NULL;
}


void *allocator_memory_block_alloc(Memory_Block *block, usize size, usize alignment, Allocator_Error *err)
{
    if (err) *err = Allocator_Error_None;

    if (block == NULL) {
        if (err) *err = Allocator_Error_Out_Of_Memory;
        return NULL;
    }

    uintptr ptr = (uintptr)(block->base) + (uintptr)(size);
    usize alignment_offset = 0;
    uintptr mask = alignment-1;
    if ((ptr & mask) != 0) {
        alignment_offset = alignment - (ptr & mask);
    }

    usize aligned_size = size + alignment_offset;

    if (block->used + aligned_size > block->capacity) {
        if (err) *err = Allocator_Error_Out_Of_Memory;
        return NULL;
    }

    void *memory = block->base + block->used + alignment_offset;
    block->used += aligned_size;
    return memory;
}


void *allocator_arena_alloc(Arena_Allocator *arena, usize new_size, usize alignment, Allocator_Error *err, Location loc)
{
    if (err) *err = Allocator_Error_None;

    usize min_size = new_size > arena->minimum_block_size ? new_size : arena->minimum_block_size;
    Allocator_Error err1;
    Memory_Block *block = arena->current_block;
    if (block == NULL) {
        block = allocator_memory_block_new(min_size, arena->block_allocator, &err1, loc);
        if (!block) {
            if (err) *err = err1;
            return NULL;
        }
        arena->current_block = block;
        arena->total_capacity += block->capacity;
    }
    void *memory = allocator_memory_block_alloc(block, new_size, alignment, &err1);
    if (err1 == Allocator_Error_Out_Of_Memory) {
        block = allocator_memory_block_new(min_size, arena->block_allocator, &err1, loc);
        if (!block) {
            if (err) *err = err1;
            return NULL;
        }
        block->prev = arena->current_block;
        arena->current_block = block;
        arena->total_capacity += block->capacity;
        memory = allocator_memory_block_alloc(block, new_size, alignment, &err1);
        if (err) *err = err1;
    }
    if (err1 == Allocator_Error_None) {
        arena->total_used += new_size;
    }
    return memory;
}


static void *arena_allocator_proc(Arena_Allocator *arena, Allocation_Mode mode, usize new_size, usize alignment, void *old_memory, usize old_size, Allocator_Error *err, Location loc)
{
    b8 zeroed = mode == Allocation_Mode_Alloc || mode == Allocation_Mode_Resize;

    if (err) *err = Allocator_Error_None;

    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            return allocator_arena_alloc(arena, new_size, alignment, err, loc);
        } break;

        case Allocation_Mode_Free_All: {
            while (arena->current_block && arena->current_block->prev) {
                Memory_Block *prev = arena->current_block->prev;
                allocator_free_loc(arena->block_allocator, arena->current_block, loc);
                arena->current_block = prev;
            }
            arena->current_block->used = 0;
            arena->total_used = 0;
            arena->total_capacity = arena->current_block->capacity;
            return NULL;
        } break;

        case Allocation_Mode_Resize_Non_Zeroed:
        case Allocation_Mode_Resize: {
            if (old_memory == NULL) {
                return allocator_arena_alloc(arena, new_size, alignment, err, loc);
            } else if (((uintptr)old_memory & (uintptr)(alignment-1)) == 0) {
                if (new_size <= old_size) {
                    return old_memory;
                }
                Memory_Block *block = arena->current_block;
                if (block != NULL) {
                    usize start = (uintptr)old_memory - (uintptr)block->base;
                    usize old_end = start + old_size;
                    usize new_end = start + new_size;
                    if (start < old_end && old_end == block->used && new_end < block->capacity) {
                        block->used = new_end;
                        arena->total_used += new_size - old_size;
                        return block->base + start;
                    }
                }
            } else if (new_size == 0) {
                if (err) *err = Allocator_Error_Mode_Not_Supported;
                return NULL;
            }

            void *new_memory = allocator_arena_alloc(arena, new_size, alignment, err, loc);
            if (new_memory == NULL) {
                return NULL;
            }
            memcpy(new_memory, old_memory, new_size > old_size ? old_size : new_size);
            if (zeroed && new_size > old_size) memset(new_memory + old_size, 0, new_size - old_size);
            return new_memory;
        } break;

        case Allocation_Mode_Free: {
            if (err) *err = Allocator_Error_Mode_Not_Supported;
            return NULL;
        } break;

        default: {
            if (err) *err = Allocator_Error_Mode_Not_Supported;
            return NULL;
        } break;
    }
    return NULL;
}


Arena_Savepoint allocator_arena_save(Arena_Allocator *arena)
{
    Arena_Savepoint sp = {0};
    if (arena->current_block) {
        sp.block = arena->current_block;
        sp.saved_used = arena->current_block->used;
    }
    return sp;
}


void allocator_arena_restore(Arena_Allocator *arena, Arena_Savepoint sp)
{
    if (sp.block == NULL) {
        allocator_arena_free_to_last_block(arena, CURRENT_LOCATION);
        return;
    }
    Memory_Block *it = arena->current_block;
    while (it != sp.block && it->prev) {
        Memory_Block *prev = it->prev;
        allocator_free(arena->block_allocator, it);
        it = prev;
    }
    assert(sp.block == it);
    it->used = sp.saved_used;
    arena->current_block = it;
}


Allocator allocator_arena(Arena_Allocator *arena)
{
    return (Allocator){
        .allocator_data = arena,
        .proc = (Allocator_Proc)arena_allocator_proc,
    };
}


// ====================[Testing Allocator]==================== //


static void tracking_append_invalid_command(Tracking_Allocator *t, void *memory, usize size, Allocation_Mode mode, Allocator_Error err, Invalid_Command_Type type, Location loc)
{
    Allocator allocator = allocator_default();
    Allocator_Error err1;
    Invalid_Command *ic = allocator_alloc(allocator, sizeof(Single_Allocation), .err = &err1);
    MY_ASSERT(err1 == Allocator_Error_None);

    ic->mode = mode;
    ic->type = type;
    ic->ptr = memory;
    ic->size = size;
    ic->err = err;
    ic->loc = loc;
    ic->next = NULL;

    t->invalid_count += 1;

    if (t->invalid_tail == NULL) {
        MY_ASSERT(t->invalid_head == NULL);
        t->invalid_head = ic;
        t->invalid_tail = ic;
    } else {
        t->invalid_tail->next = ic;
        t->invalid_tail = ic;
    }
}


static void tracking_append_allocation(Tracking_Allocator *t, void *ptr, usize size, Allocation_Mode mode, Location loc)
{
    Allocator allocator = allocator_default();
    Allocator_Error err;
    Single_Allocation *a = allocator_alloc(allocator, sizeof(Single_Allocation), .err = &err);
    MY_ASSERT(err == Allocator_Error_None);

    a->ptr = ptr;
    a->size = size;
    a->mode = mode;
    a->loc = loc;
    a->next = NULL;

    t->allocated += size;
    t->allocation_count += 1;

    if (t->allocations_tail == NULL) {
        MY_ASSERT(t->allocations_head == NULL);
        t->allocations_head = a;
        t->allocations_tail = a;
    } else {
        t->allocations_tail->next = a;
        t->allocations_tail = a;
    }
}


static void tracking_free_allocation(Tracking_Allocator *t, void *memory, usize size, Allocation_Mode mode, Allocator_Error err, Location loc)
{
    if (memory == NULL) {
        tracking_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Freeing_Null, loc);
        return;
    }

    Single_Allocation *it = t->allocations_head;
    // We need to search for allocated memory, because, if memory was freed and then immediately allocated, it can have the same pointer given by allocator
    while (it && !(it->ptr == memory && it->status == Single_Allocation_Status_Allocated)) it = it->next;

    if (!it || it->status == Single_Allocation_Status_Freed) {
        tracking_append_invalid_command(t, memory, size, mode, err, Invalid_Command_Type_Freeing_Freed, loc);
        return;
    }
    it->status = Single_Allocation_Status_Freed;

    t->freed += it->size;
    t->free_count += 1;
}


static void tracking_realloc(Tracking_Allocator *t, void *old_memory, void *new_memory, usize size, Allocation_Mode mode, Allocator_Error err, Location loc)
{
    tracking_append_allocation(t, new_memory, size, mode, loc);
    if (old_memory == NULL) return;

    Single_Allocation *it = t->allocations_head;
    // Same as in testing_free_allocation
    while (it && !(it->ptr == old_memory && it->status == Single_Allocation_Status_Allocated)) it = it->next;

    if (!it) {
        tracking_append_invalid_command(t, old_memory, size, mode, err, Invalid_Command_Type_Resize_Non_Existing, loc);
        return;
    }
    it->status = Single_Allocation_Status_Resized;

    t->freed += it->size;
    t->free_count += 1;
}


static void tracking_free_all_allocations(Tracking_Allocator *t)
{
    Single_Allocation *it = t->allocations_head;
    while (it) {
        if (it->status == Single_Allocation_Status_Allocated) {
            t->free_count += 1;
            t->freed += it->size;
            it->status = Single_Allocation_Status_Freed;
        }
        it = it->next;
    }
}


static void *tracking_allocator_proc(void *data, Allocation_Mode mode, usize new_size, usize alignment, void *old_memory, usize old_size, Allocator_Error *err, Location loc)
{
    Tracking_Allocator *t = (Tracking_Allocator*)data;
    if (t->tested_allocator.proc == NULL) t->tested_allocator = allocator_default();

    Allocator_Error err1 = Allocator_Error_None;
    void *memory = t->tested_allocator.proc(t->tested_allocator.allocator_data, mode, new_size, alignment, old_memory, old_size, &err1, loc);
    if (err) *err = err1;

    switch (mode) {
        case Allocation_Mode_Alloc_Non_Zeroed:
        case Allocation_Mode_Alloc: {
            if (err1 != Allocator_Error_None) {
                tracking_append_invalid_command(t, old_memory, new_size, mode, err1, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                tracking_append_allocation(t, memory, new_size, mode, loc);
            }
        } break;

        case Allocation_Mode_Free: {
            if (err1 != Allocator_Error_None) {
                tracking_append_invalid_command(t, old_memory, new_size, mode, err1, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                tracking_free_allocation(t, old_memory, new_size, mode, err1, loc);
            }
        } break;

        case Allocation_Mode_Resize: {
            if (err1 != Allocator_Error_None) {
                tracking_append_invalid_command(t, old_memory, new_size, mode, err1, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                tracking_realloc(t, old_memory, memory, new_size, mode, err1, loc);
            }
        } break;

        case Allocation_Mode_Free_All: {
            if (err1 != Allocator_Error_None) {
                tracking_append_invalid_command(t, old_memory, new_size, mode, err1, Invalid_Command_Type_Allocator_Error, loc);
            } else {
                tracking_free_all_allocations(t);
            }
        } break;

        default: {
            tracking_append_invalid_command(t, old_memory, new_size, mode, Allocator_Error_Mode_Not_Supported, Invalid_Command_Type_Allocator_Error, loc);
        } break;
    }

    return memory;
}


b8 allocator_tracking_ok(Tracking_Allocator *t)
{
    b8 ok = true;
    ok &= (t->allocated != t->freed);
    ok &= (t->invalid_count > 0);
    return ok;
}


void allocator_tracking_print_results(Tracking_Allocator *t, FILE *file, b8 print_all)
{
    MY_ASSERT(t->freed <= t->allocated && "Something gone horribly wrong.");

    fprintf(file, "\n== TRACKING ALLOCATOR RESULTS ==\n\n");
    fprintf(file, "Allocation count: %d\n", t->allocation_count);
    fprintf(file, "Free count:       %d\n", t->free_count);
    fprintf(file, "Allocated memory: %lu B\n", t->allocated);
    fprintf(file, "Freed memory:     %lu B\n", t->freed);
    if (t->allocated != t->freed) {
        fprintf(file, "Leaked memory:    %lu B\n", t->allocated - t->freed);
    }
    fprintf(file, "Invalid commands: %d\n", t->invalid_count);
    fprintf(file, "\n");

    b32 leaks_ok = true;
    if (t->allocated != t->freed) {
        leaks_ok = false;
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


    b32 invalid_ok = true;
    if (t->invalid_count > 0) {
        invalid_ok = false;
        fprintf(file, "WARNING: INVALID ALLOCATOR COMMANDS!\n");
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


    if (leaks_ok && invalid_ok) {
        fprintf(file, "ALL OK!\n\n");
    } else if (!leaks_ok) {
        fprintf(file, "NOT OK!\n\n");
    } else {
        fprintf(file, "SEMI-OK!\n\n");
    }
}


void allocator_tracking_init(Tracking_Allocator *testing, Allocator tested_allocator)
{
    *testing = (Tracking_Allocator){0};
    testing->tested_allocator = tested_allocator;
}


Allocator allocator_tracking(Tracking_Allocator *testing)
{
    return (Allocator) {
        .allocator_data = testing,
        .proc = tracking_allocator_proc,
    };
}


void allocator_tracking_destroy(Tracking_Allocator *testing)
{
    Allocator allocator = allocator_default();

    Single_Allocation *ait = testing->allocations_head;
    Single_Allocation *ait_next = NULL;
    while (ait) {
        ait_next = ait->next;
        MY_ASSERT(allocator_free(allocator, ait) == Allocator_Error_None);
        ait = ait_next;
    }

    Invalid_Command *iit = testing->invalid_head;
    Invalid_Command *iit_next = NULL;
    while (iit) {
        iit_next = iit->next;
        MY_ASSERT(allocator_free(allocator, iit) == Allocator_Error_None);
        iit = iit_next;
    }

    *testing = (Tracking_Allocator){0};
}


// ====================[Other]==================== //


const char *allocator_mode_str(Allocation_Mode mode)
{
    switch (mode) {
        case Allocation_Mode_Alloc:             return "Alloc";
        case Allocation_Mode_Alloc_Non_Zeroed:  return "Alloc_Non_Zeroed";
        case Allocation_Mode_Free:              return "Free";
        case Allocation_Mode_Free_All:          return "Free_All";
        case Allocation_Mode_Resize:            return "Resize";
        case Allocation_Mode_Resize_Non_Zeroed: return "Resize_Non_Zeroed";
        case _Allocation_Mode_Count: break;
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
        case _Allocator_Error_Count: break;
    }
    return "UNKNOWN";
}


const char *single_allocation_status_str(Single_Allocation_Status status)
{
    switch (status) {
        case Single_Allocation_Status_Allocated: return "Allocated";
        case Single_Allocation_Status_Resized:   return "Resized";
        case Single_Allocation_Status_Freed:     return "Freed";
    }
    return "UNKNOWN";
}


const char *invalid_command_type_str(Invalid_Command_Type type)
{
    switch (type) {
        case Invalid_Command_Type_Freeing_Null:        return "Freeing_Null";
        case Invalid_Command_Type_Freeing_Freed:       return "Freeing_Freed";
        case Invalid_Command_Type_Resize_Non_Existing: return "Resize_Non_Existing";
        case Invalid_Command_Type_Allocator_Error:     return "Allocator_Error";
    }
    return "UNKNOWN";
}

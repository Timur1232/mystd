#ifndef _ALLOCATOR_H_
#define _ALLOCATOR_H_

#include <stdio.h>
#include <assert.h>

#include "ints.h"
#include "util.h"

typedef enum {
    Allocation_Mode_Alloc,
    Allocation_Mode_Free,
    Allocation_Mode_Free_All,
    Allocation_Mode_Resize,
    Allocation_Mode_Alloc_Non_Zeroed,
    Allocation_Mode_Resize_Non_Zeroed,

    _Allocation_Mode_Count,
} Allocation_Mode;

const char *allocator_mode_str(Allocation_Mode mode);

typedef enum {
    Allocator_Error_None,
    Allocator_Error_Mode_Not_Supported,
    Allocator_Error_Out_Of_Memory,
    Allocator_Error_Invalid_Pointer,

    _Allocator_Error_Count,
} Allocator_Error;

const char *allocator_error_str(Allocator_Error err);

typedef void *(*Allocator_Proc)(void *allocator_data,
                                Allocation_Mode mode,
                                usize size, usize alignment,
                                void *old_memory, usize old_size,
                                Allocator_Error *err, Location loc);

// Allocator interface.
typedef struct {
    void *allocator_data;
    Allocator_Proc proc;
} Allocator;

// Options to pass to allocator_* functions.
// Intended usage is with allocator_* macros:
// ```c
// Allocator_Error err;
// allocator_alloc(allocator, size, .err = &err, .non_zeroed = true);
// ```
typedef struct {
    Allocator_Error *err;
    usize alignment;
    b8 non_zeroed;
} Allocator_Opt;

// Allocate `size` bytes with provided allocator. If `allocator.proc` is `NULL`, then `allocator_default()` will be used.
void *allocator_alloc_opt(Allocator allocator, usize size, Location loc, Allocator_Opt opt);
#define allocator_alloc_loc(allocator, size, loc, ...) allocator_alloc_opt(allocator, size, loc, (Allocator_Opt){ __VA_ARGS__ })
#define allocator_alloc(allocator, size, ...) allocator_alloc_loc(allocator, size, CURRENT_LOCATION, __VA_ARGS__)

// Free `ptr` with provided allocator. If `allocator.proc` is `NULL`, then `allocator_default()` will be used.
Allocator_Error allocator_free_loc(Allocator allocator, void *ptr, Location loc);
#define allocator_free(allocator, ptr) allocator_free_loc(allocator, ptr, CURRENT_LOCATION)

// Resize `ptr` with `new_size` with provided allocator. If `allocator.proc` is `NULL`, then `allocator_default()` will be used.
void *allocator_resize_opt(Allocator allocator, void *ptr, usize new_size, usize old_size, Location loc, Allocator_Opt opt);
#define allocator_resize_loc(allocator, ptr, new_size, old_size, loc, ...) allocator_resize_opt(allocator, ptr, new_size, old_size, loc, (Allocator_Opt){ __VA_ARGS__ })
#define allocator_resize(allocator, ptr, new_size, old_size, ...) allocator_resize_loc(allocator, ptr, new_size, old_size, CURRENT_LOCATION, __VA_ARGS__)

// Free all memory allocated with this allocator. If `allocator.proc` is `NULL`, then `allocator_default()` will be used.
Allocator_Error allocator_free_all_loc(Allocator allocator, Location loc);
#define allocator_free_all(allocator) allocator_free_all_loc(allocator, CURRENT_LOCATION)

// Return default allocator.
// Default allocator is just a wrapper over standart funcitons: malloc, free and realloc.
Allocator allocator_default();


typedef struct Memory_Block {
    struct Memory_Block *prev;
    void *base;
    usize used;
    usize capacity;
} Memory_Block;

// Allocate new block in block_allocator.
// Allocating `reserved + sizeof(Memory_Block)` bytes and stores Memory_Block struct at the start before data.
// Basically this:
// ```c
// block->base = block + sizeof(Memory_Block);
// ```
Memory_Block *allocator_memory_block_new(usize reserved, Allocator block_allocator, Allocator_Error *err, Location loc);

// Allocate memory inside block.
void *allocator_memory_block_alloc(Memory_Block *block, usize size, usize alignment, Allocator_Error *err);

typedef struct {
    Allocator block_allocator;
    Memory_Block *current_block;
    usize total_used;
    usize total_capacity;
    usize minimum_block_size;
} Arena_Allocator;

typedef struct {
    Memory_Block *block;
    usize saved_used;
} Arena_Savepoint;

Allocator allocator_arena(Arena_Allocator *arena);

Allocator_Error allocator_arena_init(Arena_Allocator *arena, Allocator block_allocator, usize minimum_block_reserved, Location loc);

// Initialize arena within provided buffer.
// Stores Memory_Block struct in the begining of a buffer and the rest `buffer_size - sizeof(Memory_Block)` is free for allocations.
// Basically this:
// ```c
// Memory_Block *block = buffer;
// block->base = buffer + sizeof(Memory_Block);
// ```
// Thus to have exacly `n` bytes for data, you should allocate `n + sizeof(Memory_Block)` buffer for this.
Allocator_Error allocator_arena_buffer_init(Arena_Allocator *arena, void *buffer, usize buffer_size);

// Allocate requested size inside block.
// If current block doesn't have enough memory, then it will allocate new one.
// If requested size is bigger than minimum_block_size, then it will allocate new block with this size to fit the allocation.
void *allocator_arena_alloc(Arena_Allocator *arena, usize size, usize alignment, Allocator_Error *err, Location loc);

// Free all allocated blocks but last one.
// When using `Allocator` interface this function is called an `allocator_free_all` call.
void allocator_arena_free_to_last_block(Arena_Allocator *arena, Location loc);

// Save current arena state.
// If current_block is NULL, then it would return zeroed Arena_Savepoint (block = NULL and saved_used = 0).
Arena_Savepoint allocator_arena_save(Arena_Allocator *arena);

// Restore arena state by freeng all blocks up to saved in Arena_Savepoint.
// Passing zeroed savepoint (block = NULL and saved_used = 0) is equivalent to
// `allocator_arena_free_to_last_block` or `allocator_free_all` call.
void allocator_arena_restore(Arena_Allocator *arena, Arena_Savepoint sp);

// Destroy all allocated memory blocks.
void allocator_arena_destroy(Arena_Allocator *arena, Location loc);


typedef enum {
    Single_Allocation_Status_Allocated,
    Single_Allocation_Status_Resized,
    Single_Allocation_Status_Freed,
} Single_Allocation_Status;

const char *single_allocation_status_str(Single_Allocation_Status status);

typedef struct Single_Allocation {
    void *ptr;
    usize size;
    Allocation_Mode mode;
    Location loc;
    Single_Allocation_Status status;
    struct Single_Allocation *next;
} Single_Allocation;

typedef enum {
    Invalid_Command_Type_Freeing_Null,
    Invalid_Command_Type_Freeing_Freed,
    Invalid_Command_Type_Resize_Non_Existing,
    Invalid_Command_Type_Allocator_Error,
} Invalid_Command_Type;

const char *invalid_command_type_str(Invalid_Command_Type type);

typedef struct Invalid_Command {
    void *ptr;
    usize size;
    Allocation_Mode mode;
    Allocator_Error err;
    Invalid_Command_Type type;
    Location loc;
    struct Invalid_Command *next;
} Invalid_Command;

// Allocator for detectiong memory leaks and invalid allocator commands.
//
// This allocator passes all command to tested_allocator and collects
// statistics for all allocations and detects invalid commands (such freeing
// freed memory, or if tested allocator returns error).
typedef struct {
    Allocator tested_allocator;
    Single_Allocation *allocations_head;
    Single_Allocation *allocations_tail;
    int allocation_count;
    int free_count;
    Invalid_Command *invalid_head;
    Invalid_Command *invalid_tail;
    int invalid_count;
    usize allocated;
    usize freed;
} Tracking_Allocator;

void allocator_tracking_init(Tracking_Allocator *t, Allocator tested_allocator);
Allocator allocator_tracking(Tracking_Allocator *t);

void allocator_tracking_print_results(Tracking_Allocator *t, FILE *file, b8 print_all);

// Destroy linked lists for allocations and invalid commands. Doesn't free tested_allocator.
void allocator_tracking_destroy(Tracking_Allocator *t);


#endif // _ALLOCATOR_H_

#ifndef _ALLOCATOR_H_
#define _ALLOCATOR_H_

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#include "ints.h"
#include "util.h"

typedef enum {
    Allocation_Mode_Alloc,
    Allocation_Mode_Alloc_Non_Zeroed,
    Allocation_Mode_Free,
    Allocation_Mode_Free_All,
    Allocation_Mode_Resize,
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

// TODO: Add alignment
// TODO: Add returning error instead of just NULL
typedef void *(*Allocator_Proc)(void *data, void *ptr, usize size, Allocation_Mode mode, Allocator_Error *err, Location loc);

// Allocator interface.
typedef struct {
    void *data;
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
    b8 non_zeroed;
} Allocator_Opt;

void *allocator_alloc_opt(Allocator allocator, usize size, Location loc, Allocator_Opt opt);
#define allocator_alloc_loc(allocator, size, loc, ...) allocator_alloc_opt(allocator, size, loc, (Allocator_Opt){ __VA_ARGS__ })
#define allocator_alloc(allocator, size, ...) allocator_alloc_loc(allocator, size, CURRENT_LOCATION, __VA_ARGS__)

Allocator_Error allocator_free_loc(Allocator allocator, void *ptr, Location loc);
#define allocator_free(allocator, ptr) allocator_free_loc(allocator, ptr, CURRENT_LOCATION)

void *allocator_resize_opt(Allocator allocator, void *ptr, usize size, Location loc, Allocator_Opt opt);
#define allocator_resize_loc(allocator, ptr, size, loc, ...) allocator_resize_opt(allocator, ptr, size, loc, (Allocator_Opt){ __VA_ARGS__ })
#define allocator_resize(allocator, ptr, size, ...) allocator_resize_loc(allocator, ptr, size, CURRENT_LOCATION, __VA_ARGS__)

Allocator_Error allocator_free_all_loc(Allocator allocator, Location loc);
#define allocator_free_all(allocator) allocator_free_all_loc(allocator, CURRENT_LOCATION)

// Return default allocator.
// Default allocator is just a wrapper over standart funcitons: malloc, free and realloc.
Allocator allocator_default();


typedef struct {
    void *base;
    void *last_allocation;
    usize capacity;
    usize allocated;
} Arena_Allocator;

void allocator_arena_init(Arena_Allocator *arena, void *buffer, usize buffer_size);
Allocator allocator_arena(Arena_Allocator *arena);


typedef struct Dynamic_Arena_Block {
    Arena_Allocator arena;
    struct Dynamic_Arena_Block *next;
} Dynamic_Arena_Block;

typedef struct {
    Dynamic_Arena_Block *blocks;
    Dynamic_Arena_Block *oob_blocks;
    isize blocks_count;
    isize oob_blocks_count;
    usize default_block_size;
} Dynamic_Arena_Allocator;


typedef enum {
    Single_Allocation_Status_Allocated,
    Single_Allocation_Status_Reallocated,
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
    Invalid_Command_Type_Realloc_Non_Existing,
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
} Testing_Allocator;

void allocator_testing_init(Testing_Allocator *testing, Allocator tested_allocator);
Allocator allocator_testing(Testing_Allocator *testing);

b8 allocator_testing_print_results(Testing_Allocator *t, FILE *file, b8 print_all);

// Destroy linked lists for allocations and invalid commands. Doesn't free tested_allocator.
void allocator_testing_destroy(Testing_Allocator *testing);


#ifdef ALLOCATOR_IMPLEMENTATION
#include "src/allocator.c"
#endif // ALLOCATOR_IMPLEMENTATION

#endif // _ALLOCATOR_H_

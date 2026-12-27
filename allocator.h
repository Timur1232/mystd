// TODO: Instead of returning error and accepting pointer to memory by pointer, do the other way: returning pointer to memory and accepting err by pointer (if err is nil then not writing to it).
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
    Allocation_Mode_Realloc,
} Allocation_Mode;

const char *allocator_mode_str(Allocation_Mode mode);

typedef enum {
    Allocator_Error_None,
    Allocator_Error_Out_Of_Memory,
    Allocator_Error_Invalid_Pointer,
    Allocator_Error_Mode_Not_Supported,
} Allocator_Error;

const char *allocator_error_str(Allocator_Error err);

// TODO: Add alignment
// TODO: Add returning error instead of just NULL
typedef Allocator_Error (*Allocator_Proc)(void *data, void *ptr, usize size, Allocation_Mode mode, Location loc);

typedef struct {
    void *data;
    Allocator_Proc proc;
} Allocator;

typedef struct {
    b8 non_zeroed;
} Allocator_Opt;

Allocator_Error allocator_alloc_opt(Allocator allocator, usize size, void *ptr, Allocator_Opt opt, Location loc);
#define allocator_alloc_loc(allocator, size, dst, loc, ...) allocator_alloc_opt(allocator, size, dst, (Allocator_Opt){ __VA_ARGS__ }, loc)
#define allocator_alloc(allocator, size, dst, ...) allocator_alloc_loc(allocator, size, dst, CURRENT_LOCATION, __VA_ARGS__)

Allocator_Error allocator_free_loc(Allocator allocator, void *ptr, Location loc);
#define allocator_free(allocator, ptr) allocator_free_loc(allocator, ptr, CURRENT_LOCATION)

Allocator_Error allocator_realloc_loc(Allocator allocator, void *ptr, usize size, Location loc);
#define allocator_realloc(allocator, ptr, size) allocator_realloc_loc(allocator, ptr, size, CURRENT_LOCATION)

Allocator_Error allocator_free_all_loc(Allocator allocator, Location loc);
#define allocator_free_all(allocator) allocator_free_all_loc(allocator, CURRENT_LOCATION)

Allocator allocator_default();


typedef struct {
    void *base;
    usize allocated;
    usize count;
} Arena_Allocator;

void allocator_arena_init(Arena_Allocator *arena, void *buffer, usize buffer_size);
Allocator allocator_arena(Arena_Allocator *arena);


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
    int allocation_count;
    int free_count;
    Invalid_Command *invalid_head;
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

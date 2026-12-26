//
// This module uses type punning to get base of dynamic array and size of item to manage allocations.
//
// To create dynamic array, put `Dynamic_Array_Base` field at start of your structure and a pointer to items:
//
// ```c
// typedef struct {
//     Dynamic_Array_Base base;
//     Your_Type *items;
// } Your_DA
// ```
//
// Field names doesn't matter due to type punning.
//
// To initialize dynamic array you need initialize base with, at least, `.item_size` in bytes.
//
#ifndef _DYNAMIC_ARRAY_H_
#define _DYNAMIC_ARRAY_H_

#include <string.h>

// #ifdef DA_IMPLEMENTATION
// #   define ALLOCATOR_IMPLEMENTATION
// #   define BITS_IMPLEMENTATION
// #endif // DA_IMPLEMENTATION

#include "allocator.h"
#include "bits.h"

#ifndef DA_DEFAULT_CAPACITY
#   define DA_DEFAULT_CAPACITY 256
#endif // DA_DEFAULT_CAPACITY

// Must be at the start of your structure:
//
// ```c
// typedef struct {
//     Dynamic_Array_Base base;
//     Your_Type *items;
// } Your_DA;
// ```
typedef struct {
    usize item_size;
    isize count;
    isize capacity;
    Allocator allocator;
} Dynamic_Array_Base;


// Example:
// ```c
// My_DA da = {0};
// da.base = da_base_default(My_Type);
// ```
#define da_base_with_allocator(item_type, _allocator) ((Dynamic_Array_Base){ .item_size = sizeof(item_type), .allocator = (_allocator) })
#define da_base_default(item_type) da_base_with_allocator(item_type, allocator_default())

void da_grow_if_needed(void *da, isize target_capacity);

// Returns pointer to added elem
void *da_append(void *da, void *item);

// Returns pointer to first added elem
void *da_append_arr(void *da, void *items, isize items_count);

void *da_pop(void *da);
void da_clear(void *da);
void da_free(void *da);

#define da_get_items_ptr(da) ((da) + sizeof(Dynamic_Array_Base))


#ifdef DA_IMPLEMENTATION
#include "src/dynamic_array.c"
#endif // DA_IMPLEMENTATION

#endif // _DYNAMIC_ARRAY_H_

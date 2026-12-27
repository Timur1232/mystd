//
// This module uses type punning to get base of dynamic array and size of item
// to manage allocations.
//
// To create dynamic array, put `Dynamic_Array_Base` field at **start (!!)** of
// your structure and a **pointer to items right after that**:
// ```c
// typedef struct {
//     Dynamic_Array_Base base;
//     Your_Type *items;
// } Your_DA
// ```
//
// Field names doesn't matter due to type punning.
//
// You can add any field after required:
// ```c
// typedef struct {
//     Dynamic_Array_Base base;
//     Ini_Elem elems;
//     String_View name;
// } Ini_Section;
// ```
//
// To initialize dynamic array you need initialize base with, at least,
// `.item_size` in bytes. `allocator` field can be zero -- all procedures will
// then use the default allocator. Use `da_base_default` or
// `da_base_with_allocator` macro like this:
// ```c
// My_DA da = {0};
// da_base_default(&da);
// ```
//
#ifndef _DYNAMIC_ARRAY_H_
#define _DYNAMIC_ARRAY_H_

#include <string.h>

#ifdef DA_DEPS_IMPLEMENTATION
#   define ALLOCATOR_IMPLEMENTATION
#   define BITS_IMPLEMENTATION
#   include "allocator.h"
#   include "bits.h"
#endif // DA_DEPS_IMPLEMENTATION

#include "allocator.h"
#include "bits.h"

#ifndef DA_DEFAULT_CAPACITY
#   define DA_DEFAULT_CAPACITY 256
#endif // DA_DEFAULT_CAPACITY

// Must be at the start of your structure before pointer to items:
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


// Initialize dynamic array with provided allocator. 
//
// Example:
// ```c
// Allocator allocator = ...;
// ...
// My_DA da = {0};
// da_base_with_allocator(&da, allocator);
// ```
#define da_base_with_allocator(da, _allocator) ((da)->base = (Dynamic_Array_Base){ .item_size = sizeof(*(da)->items), .allocator = (_allocator) })

// Initialize dynamic array with default allocator.
//
// Example:
// ```c
// My_DA da = {0};
// da_base_default(&da);
// ```
#define da_base_default(da) da_base_with_allocator(da, allocator_default())

// Grow memory to at least `target_capacity`.
void da_grow_if_needed(void *da, isize target_capacity);

// Append provided item to end of da. Returns pointer to added elem.
void *da_append(void *da, void *item);

// Append array of items to the end of da. Returns pointer to first added elem.
void *da_append_arr(void *da, void *items, isize items_count);

// Remove last elem and return pointer to it.
// It is better to dereference returned item right away to avoid holding pointer to an empty slot.
void *da_pop(void *da);

// Reset dynamic array. Doesn't free memory.
void da_clear(void *da);

// Free allocated memory and reset dynamic array.
void da_free(void *da);

// Gets pointer to items stored in array. Used for type punning inside all da_* procs.
#define da_get_items_ptr(da) ((da) + sizeof(Dynamic_Array_Base))


#ifdef DA_IMPLEMENTATION
#include "src/dynamic_array.c"
#endif // DA_IMPLEMENTATION

#endif // _DYNAMIC_ARRAY_H_

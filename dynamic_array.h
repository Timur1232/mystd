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
// Field name of base doesn't matter due to type punning. But name for items
// should be `items` because it used in `da_init_default` and
// `da_init_with_allocator`.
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
// then use the default allocator. Use `da_init_default` or
// `da_init_with_allocator` macro like this:
// ```c
// My_DA da = {0};
// da_init_default(&da);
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
#include "util.h"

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
    Allocator allocator;
    usize item_size;
    isize count;
    isize capacity;
} Dynamic_Array_Base;


// Create Dynamic_Array_Base with provided allocator.
//
// Use if pointer to stored items not called `items`. If it is, then use `da_init_with_allocator`.
//
// Example:
// ```c
// Allocator allocator = ...;
// ...
// My_DA da = {0};
// da.base = da_base_with_allocator(sizeof(*da.elems), allocator);
// ```
#define da_base_with_allocator(_item_size, _allocator) ((Dynamic_Array_Base){.item_size = _item_size, .allocator = _allocator})

// Create Dynamic_Array_Base with default allocator.
//
// Use if pointer to stored items not called `items`. If it is, then use `da_init_default`.
//
// Example:
// ```c
// My_DA da = {0};
// da.base = da_base_default(sizeof(*da.elems));
// ```
#define da_base_default(_item_size) da_base_with_allocator(_item_size, allocator_default())

// Initialize dynamic array with provided allocator.
//
// NOTE: Only works if pointer to stored items called `items`. If it not, then
// use `da_base_with_allocator`.
//
// Example:
// ```c
// Allocator allocator = ...;
// ...
// My_DA da = {0};
// da_init_with_allocator(&da, allocator);
// ```
#define da_init_with_allocator(da, _allocator) ((da)->base = da_base_with_allocator(sizeof(*(da)->items), _allocator))

// Initialize dynamic array with default allocator.
//
// NOTE: Only works if pointer to stored items called `items`.
//
// Example:
// ```c
// My_DA da = {0};
// da_init_default(&da);
// ```
#define da_init_default(da) da_init_with_allocator(da, allocator_default())

// Grow memory to at least `target_capacity`.
void da_grow_if_needed(void *da, isize target_capacity, Location loc);

// Append provided item to end of da. Returns pointer to added elem.
void *da_append_loc(void *da, void *item, Location loc);
#define da_append(da, item) da_append_loc(da, item, CURRENT_LOCATION)

// Append array of items to the end of da. Returns pointer to first added elem.
void *da_append_arr_loc(void *da, void *items, isize items_count, Location loc);
#define da_append_arr(da, items, items_count) da_append_arr_loc(da, items, items_count, CURRENT_LOCATION)

// Remove last elem and return pointer to it.
// It is better to dereference returned item right away to avoid holding pointer to an empty slot.
void *da_pop_loc(void *da, Location loc);
#define da_pop(da) da_pop_loc(da, CURRENT_LOCATION)

// Reset dynamic array. Doesn't free memory.
void da_clear_loc(void *da, Location loc);
#define da_clear(da) da_clear_loc(da, CURRENT_LOCATION)

// Free allocated memory and reset dynamic array.
Allocator_Error da_free_loc(void *da, Location loc);
#define da_free(da) da_free_loc(da, CURRENT_LOCATION)

// Gets pointer to items stored in array. Used for type punning inside all da_* procs.
#define da_get_items_ptr(da) ((da) + sizeof(Dynamic_Array_Base))


#ifdef DA_IMPLEMENTATION
#include "src/dynamic_array.c"
#endif // DA_IMPLEMENTATION

#endif // _DYNAMIC_ARRAY_H_

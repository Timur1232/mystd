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
void da_append(void *da, void *item);
void da_append_arr(void *da, void *items, isize items_count);
void *da_pop(void *da);
void da_clear(void *da);
void da_free(void *da);

#define da_get_items_ptr(da) ((da) + sizeof(Dynamic_Array_Base))


#ifdef DA_IMPLEMENTATION
#undef DA_IMPLEMENTATION

void da_grow_if_needed(void *da, isize target_capacity)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->item_size > 0);
    void **items_ptr = da_get_items_ptr(da);
    if (da_base->capacity < target_capacity) {
        u64 bits_needed = next_pow2_u64(target_capacity);
        if (1 << bits_needed < DA_DEFAULT_CAPACITY) {
            da_base->capacity = DA_DEFAULT_CAPACITY;
        } else {
            da_base->capacity = 1 << bits_needed;
        }
        *items_ptr = allocator_realloc(da_base->allocator, *items_ptr, da_base->capacity * da_base->item_size);
        assert(*items_ptr != NULL);
    }
}


void da_append(void *da, void *item)
{
    da_append_arr(da, item, 1);
}


void da_append_arr(void *da, void *items, isize items_count)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->item_size > 0);
    da_grow_if_needed(da, da_base->count+items_count);
    void **items_ptr = da_get_items_ptr(da);
    void *offset = *items_ptr + da_base->count * da_base->item_size;
    memcpy(offset, items, items_count * da_base->item_size);
    da_base->count += items_count;
}


void *da_pop_sized(void *da)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->count > 0);
    assert(da_base->item_size > 0);
    void **items_ptr = da_get_items_ptr(da);
    void *last = *items_ptr + da_base->count * da_base->item_size;
    da_base->count -= 1;
    return last;
}


void da_clear(void *da)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    da_base->count = 0;
}


void da_free(void *da)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->item_size > 0);
    void **items_ptr = da_get_items_ptr(da);
    allocator_free(da_base->allocator, *items_ptr);
    da_base->count = 0;
    da_base->capacity = 0;
    *items_ptr = NULL;
}

#endif // DA_IMPLEMENTATION

#endif // _DYNAMIC_ARRAY_H_

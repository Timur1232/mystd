#ifndef _DYNAMIC_ARRAY_C_
#define _DYNAMIC_ARRAY_C_

#include "../dynamic_array.h"


void da_grow_if_needed(void *da, isize target_capacity, Location loc)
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
        // printf("da_base->capacity = %ld\n", da_base->capacity);
        // printf("da_base->item_size = %ld\n", da_base->item_size);
        assert(allocator_realloc_loc(da_base->allocator, items_ptr, da_base->capacity * da_base->item_size, loc) == Allocator_Error_None);
        assert(*items_ptr != NULL);
    }
}


void *da_append_loc(void *da, void *item, Location loc)
{
    return da_append_arr_loc(da, item, 1, loc);
}


void *da_append_arr_loc(void *da, void *items, isize items_count, Location loc)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->item_size > 0);
    da_grow_if_needed(da, da_base->count+items_count, loc);
    void **items_ptr = da_get_items_ptr(da);
    void *offset = *items_ptr + da_base->count * da_base->item_size;
    memcpy(offset, items, items_count * da_base->item_size);
    da_base->count += items_count;
    return offset;
}


void *da_pop(void *da)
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

#endif // _DYNAMIC_ARRAY_C_

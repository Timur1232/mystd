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
        isize old_size = da_base->capacity;
        if (1 << bits_needed < DA_DEFAULT_CAPACITY) {
            da_base->capacity = DA_DEFAULT_CAPACITY;
        } else {
            da_base->capacity = 1 << bits_needed;
        }
        Allocator_Error err;
        *items_ptr = allocator_resize_loc(da_base->allocator, *items_ptr, da_base->capacity * da_base->item_size, old_size, loc, .err = &err);
        assert(err == Allocator_Error_None);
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


void *da_pop_loc(void *da, Location loc)
{
    (void)loc;
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->count > 0);
    assert(da_base->item_size > 0);
    void **items_ptr = da_get_items_ptr(da);
    void *last = *items_ptr + da_base->count * da_base->item_size;
    da_base->count -= 1;
    return last;
}


void da_clear_loc(void *da, Location loc)
{
    (void)loc;
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    da_base->count = 0;
}


Allocator_Error da_free_loc(void *da, Location loc)
{
    Dynamic_Array_Base *da_base = (Dynamic_Array_Base*)da;
    assert(da_base->item_size > 0);
    void **items_ptr = da_get_items_ptr(da);
    da_base->count = 0;
    da_base->capacity = 0;
    *items_ptr = NULL;
    return allocator_free_loc(da_base->allocator, *items_ptr, loc);
}

#endif // _DYNAMIC_ARRAY_C_

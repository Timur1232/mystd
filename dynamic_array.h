//
// This module heavelly relies on macros to make all functionality generic.
//
// To create dynamic array, first define struct with theese fields (below). Fields names must be same as shown in example. Order can be any. Types for `data` is any pointer for your task. Types for `count` and `capacity` should be `size_t`.
//
// ```c
// typedef struct {
//     My_Type *data;
//     size_t count;
//     size_t capacity;
//     Allocator allocator;
// } My_DA;
// ```
//
// Then you can use it with macros, defined in here.
//
#ifndef _DYNAMIC_ARRAY_H_
#define _DYNAMIC_ARRAY_H_

#include <cstring>

#include "allocator.h"

#ifndef DA_DEFAULT_CAPACITY
#   define DA_DEFAULT_CAPACITY 256
#endif // DA_DEFAULT_CAPACITY

#define da_default(da_type) (da_type){ .allocator = allocator_default() }

#define da_grow_if_needed(da, target_size) do {                                          \
        if ((da)->data == NULL) {                                                        \
            (da)->data = allocator_alloc((da)->allocator, DA_DEFAULT_CAPACITY);          \
            (da)->capacity = DA_DEFAULT_CAPACITY;                                        \
        } else if ((da)->count >= (da)->capacity) {                                      \
            (da)->capacity *= 2;                                                         \
            (da)->data = allocator_realloc((da)->allocator, (da)->data, (da)->capacity); \
        }                                                                                \
    } while (0)

#define da_append(da, elem) do {                \
        da_grow_if_needed((da), (da)->count+1); \
        (da)->data[(da)->count++] = elem;       \
    } while (0)

#define da_pop(da) (da)->data[assert((da)->count > 0 && "Count is zero"), --(da)->count]
#define da_clear(da) (da)->count = 0
#define da_free(da) do { allocator_free((da)->allocator, (da)->data); *(da) = {0}; } while (0)

#define da_append_arr(da, arr, count) do {            \
        da_grow_if_needed((da), (da)->count + count); \
        void *offset = (da)->data + (da)->count;      \
        memcpy(offset, arr, count);                   \
    } while (0)


#endif // _DYNAMIC_ARRAY_H_

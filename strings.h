// TODO: Decrease amount of macros
#ifndef _STRINGS_H_
#define _STRINGS_H_

#include "util.h"
#include <string.h>

#ifdef STRINGS_DEPS_IMPLEMENTATION
#   define ALLOCATOR_IMPLEMENTATION
#   define DA_IMPLEMENTATION
#   define DA_DEPS_IMPLEMENTATION
#   include "allocator.h"
#   include "dynamic_array.h"
#endif // STRINGS_DEPS_IMPLEMENTATION

#include "allocator.h"
#include "dynamic_array.h"

typedef struct {
    const char *data;
    isize count;
} String_View;

#define SV_FMT "%.*s"
#define SV_ARG(sv) (int)sv.count, sv.data

#define sv_from_parts(cstr, _count) (String_View){.data = (cstr), .count = (_count)}
#define SV_LIT(cstr_lit) sv_from_parts(cstr_lit, sizeof(cstr_lit)-1) /* removing '\0' byte */
#define sv_from_cstr(cstr) sv_from_parts(cstr, strlen(cstr))

int sv_cmp(String_View sv1, String_View sv2);

String_View sv_clone_loc(String_View sv, Allocator allocator, Location loc);
#define sv_clone(sv, allocator) sv_clone_loc(sv, allocator, CURRENT_LOCATION);

void sv_destroy_loc(String_View sv, Allocator allocator, Location loc);
#define sv_destroy(sv, allocator) sv_destroy_loc(sv, allocator, CURRENT_LOCATION)

typedef struct {
    Dynamic_Array_Base base;
    char *items;
} String_Builder;

// Initialize sb with provided allocator.
// ```c
// Allocator allocator = ...;
// ...
// String_Builder sb = {0};
// sb_with_allocator(&sb, allocator);
// ```
#define sb_with_allocator(sb, allocator) da_base_with_allocator(sb, allocator)

// Initialize sb with default allocator.
// ```c
// String_Builder sb = {0};
// sb_default(&sb);
// ```
#define sb_default(sb) da_base_default(sb)

#define sb_to_sv(sb) sv_from_parts((sb)->base.data, (sb)->base.count)

#define sb_append da_append
#define sb_pop da_pop
#define sb_clear da_clear
#define sb_free da_free

#define sb_append_zero(sb) do { \
        char __zero_ = '\0'; \
        sb_append(sb, &__zero_); \
    } while (0)

#define sb_append_sv(sb, sv) da_append_arr((sb), (sv).items, (sv).base.count)
#define sb_append_cstr(sb, cstr) da_append_arr((sb), (cstr), strlen((cstr)))


#ifdef STRINGS_IMPLEMENTATION
#include "src/strings.c"
#endif // STRINGS_IMPLEMENTATION

#endif // _STRINGS_H_

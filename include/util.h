#ifndef _UTIL_H_
#define _UTIL_H_

#include "ints.h"

// Source location for diagnostics and reports.
typedef struct {
    const char *file;
    const char *function;
    int line;
} Location;

// Get the current source location.
// Usual pattern in this codebase:
// ```c
// void some_function_loc(int a, Location loc);
// #define some_function(a) some_function_loc(a, CURRENT_LOCATION)
// ```
#define CURRENT_LOCATION ((Location){.file = __FILE__, .function = __FUNCTION__, .line = __LINE__})

#define LOC_FMT "%s:%d (%s)"
#define LOC_ARG(loc) loc.file, loc.line, loc.function


void my_assert_fn(b32 expr, const char *message, const char* expr_str, Location loc);

#ifndef MY_ASSERT_DISABLE
#   define MY_ASSERT_LOC(expr, loc) my_assert_fn(expr, NULL, #expr, loc)
#   define MY_ASSERT(expr) my_assert_fn(expr, NULL, #expr, CURRENT_LOCATION)
#   define MY_ASSERT_MSG_LOC(expr, message, loc) my_assert_fn(expr, message, #expr, loc)
#   define MY_ASSERT_MSG(expr, message) my_assert_fn(expr, message, #expr, CURRENT_LOCATION)
#else
#   define MY_ASSERT_LOC(expr, loc) // Disabled assert
#   define MY_ASSERT(expr) // Disabled assert
#   define MY_ASSERT_MSG_LOC(expr, message, loc) // Disabled assert
#   define MY_ASSERT_MSG(expr, message) // Disabled assert
#endif // MY_ASSERT_DISABLE


uint align_formula(uint size, uint align);

// Defer macro. To use it the function must have two things:
// 1. `defer:` lable at the end;
// 2. `result` variable at the top.
// Result variable can be of any type (usually boolean for indicating an error).
// The type of `result_val` passed to this macro must match or coerse to result variable.
#define return_defer(result_val) do { result = result_val; goto defer; } while (0)

#endif // _UTIL_H_

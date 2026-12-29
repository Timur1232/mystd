#include "util.h"

#include <stdio.h>


void my_assert_fn_fail(const char *message, const char *expr_str, Location loc) __attribute__((__cold__));
inline void my_assert_fn_fail(const char *message, const char *expr_str, Location loc)
{
    fprintf(stderr, ""LOC_FMT": [ASSERT FIRED] `%s` is false", LOC_ARG(loc), expr_str);
    if (message) {
        fprintf(stderr, ", %s", message);
    }
    fprintf(stderr, "\n");
    exit(1);
}

inline void my_assert_fn(b32 expr, const char *message, const char *expr_str, Location loc)
{
    if (!expr) {
        my_assert_fn_fail(message, expr_str, loc);
    }
}


uint align_formula(uint size, uint align)
{
    uint result = size + align-1;
    return result - result % align;
}

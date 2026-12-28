#ifndef _UTIL_C_
#define _UTIL_C_

#include "../util.h"

uint align_formula(uint size, uint align)
{
    uint result = size + align-1;
    return result - result % align;
}

#endif // _UTIL_C_

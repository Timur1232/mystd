#ifndef _BITS_H_
#define _BITS_H_

#include "ints.h"

#define bits_extract(source, offset, bits) ((source >> offset) & ((1 << bits) - 1))
#define bits_insert(original, source, offset, bits) ((original & ~(((1<<bits) - 1)<<offset)) | ((source&((1<<bits) - 1)) << offset))

u32 next_pow2_u32(u32 x);
u64 next_pow2_u64(u64 x);

#ifdef BITS_IMPLEMENTATION
#undef BITS_IMPLEMENTATION

u32 next_pow2_u32(u32 x)
{
    if (x <= 1) return 1;
    return 1u << (32u - (uint)__builtin_clz(x - 1));
}

u64 next_pow2_u64(u64 x)
{
    if (x <= 1) return 1;
    return 1ull << (64u - (uint)__builtin_clzll(x - 1));
}

#endif // BITS_IMPLEMENTATION

#endif // _BITS_H_

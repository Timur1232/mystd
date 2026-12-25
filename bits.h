#ifndef _BITS_H_
#define _BITS_H_

#include "ints.h"

#define bits_extract(source, offset, bits) ((source >> offset) & ((1 << bits) - 1))
#define bits_insert(original, source, offset, bits) ((original & ~(((1<<bits) - 1)<<offset)) | ((source&((1<<bits) - 1)) << offset))

#ifndef count_leading_zeros_u32
#   define count_leading_zeros_u32(a) __builtin_clz(a)
#endif // count_leading_zeros_u32

// Returns index of most left (in LE format) one. If a = 0, then returns -1.
//
// 001100101
//   ^
//   6
//
// 000000000
//          ^
//         -1
#define most_significant_one_u32(a) (sizeof(u32)*8 - count_leading_zeros_u32(a) - 1)

u8 rotate_left_u8(u8 a, uint size, uint offset);
u8 rotate_right_u8(u8 a, uint size, uint offset);

u32 next_pow2_u32(u32 x);
u64 next_pow2_u64(u64 x);

#ifdef BITS_IMPLEMENTATION
#undef BITS_IMPLEMENTATION

u8 rotate_left_u8(u8 a, uint size, uint offset)
{
    assert(size <= sizeof(u8)*8);
    offset = offset % size;
    if (offset == 0) return a;
    u8 t = bits_extract(a << offset, 0, size);
    u8 offset_to_copy = size - offset;
    return bits_insert(t, (a >> offset_to_copy), 0, offset);
}


u8 rotate_right_u8(u8 a, uint size, uint offset)
{
    assert(size <= sizeof(u8)*8);
    offset = offset % size;
    if (offset == 0) return a;
    u8 t = bits_extract(a, 0, size);
    t = t >> offset;
    u8 offset_to_copy = size - offset;
    return bits_insert(t, a, offset_to_copy, offset);
}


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

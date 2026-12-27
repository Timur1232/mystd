#ifndef _BITS_C_
#define _BITS_C_

#include "../bits.h"
#include <assert.h>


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


// TODO: Change __builtin* to my aliaces
u32 next_pow2_u32(u32 x)
{
    if (x <= 1) return 1;
    return 1u << (32u - (uint)__builtin_clz(x - 1));
}

// TODO: Change __builtin* to my aliaces
u64 next_pow2_u64(u64 x)
{
    if (x <= 1) return 1;
    return 1ull << (64u - (uint)__builtin_clzll(x - 1));
}

#endif // _BITS_C_

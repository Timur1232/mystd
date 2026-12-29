#include "bits.h"

#include "util.h"

u8 rotate_left_u8(u8 a, uint size, uint offset)
{
    MY_ASSERT(size <= sizeof(u8)*8);
    offset = offset % size;
    if (offset == 0) return a;
    u8 t = bits_extract(a << offset, 0, size);
    u8 offset_to_copy = size - offset;
    return bits_insert(t, (a >> offset_to_copy), 0, offset);
}


u8 rotate_right_u8(u8 a, uint size, uint offset)
{
    MY_ASSERT(size <= sizeof(u8)*8);
    offset = offset % size;
    if (offset == 0) return a;
    u8 t = bits_extract(a, 0, size);
    t = t >> offset;
    u8 offset_to_copy = size - offset;
    return bits_insert(t, a, offset_to_copy, offset);
}


inline b32 is_power_of_two_u32(u32 x)
{
    if (x == 0) return false;
    return (x & (x-1)) == 0;
}


inline b32 is_power_of_two_uintptr(uintptr x)
{
    if (x == 0) return false;
    return (x & (x-1)) == 0;
}


// TODO: Change __builtin* to my aliaces
inline u32 next_pow2_u32(u32 x)
{
    if (x <= 1) return 1;
    return 1u << (32u - (uint)__builtin_clz(x - 1));
}

// TODO: Change __builtin* to my aliaces
inline u64 next_pow2_u64(u64 x)
{
    if (x <= 1) return 1;
    return 1ull << (64u - (uint)__builtin_clzll(x - 1));
}

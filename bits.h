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

#include "src/bits.h"

#endif // BITS_IMPLEMENTATION

#endif // _BITS_H_

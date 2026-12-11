#ifndef _BITS_H_
#define _BITS_H_

#define bits_extract(source, offset, bits) ((source >> offset) & (1 << bits - 1))
#define bits_insert(original, source, offset, bits) ((original & ~((1<<bits - 1)<<offset)) | ((source&(1<<bits - 1)) << offset))

#endif // _BITS_H_

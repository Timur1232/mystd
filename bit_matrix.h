#ifndef _BIT_MATRIX_H_
#define _BIT_MATRIX_H_

#include <assert.h>
#include <stdio.h>

#ifdef BIT_MATRIX_DEPS_IMPLEMENTATION
#   define ALLOCATOR_IMPLEMENTATION
#   include "allocator.h"
#endif // BIT_MATRIX_DEPS_IMPLEMENTATION

#include "allocator.h"

#include "ints.h"

// TODO: Rewrite using bits.h

typedef struct {
    u8 *base;
    isize rows, cols;
} Bit_Matrix;

void bit_matrix_init(Bit_Matrix *m, isize rows, isize cols, Allocator allocator);

isize bit_matrix_byte_count(Bit_Matrix m);
isize bit_matrix_elems_count(Bit_Matrix m);

u8 bit_matrix_get(Bit_Matrix m, isize row, isize col);
void bit_matrix_set(Bit_Matrix m, isize row, isize col, b8 bit);

void bit_matrix_print(Bit_Matrix m, bool new_line);


#ifdef BIT_MATRIX_IMPLEMENTATION
#include "src/bit_matrix.c"
#endif // BIT_MATRIX_IMPLEMENTATION

#endif // _BIT_MATRIX_H_

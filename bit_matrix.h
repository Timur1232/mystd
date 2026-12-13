#ifndef _BIT_MATRIX_H_
#define _BIT_MATRIX_H_

#include <assert.h>
#include <stdio.h>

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
#undef BIT_MATRIX_IMPLEMENTATION

isize bit_matrix_byte_count(Bit_Matrix m)
{
    isize total_bits = m.rows*m.cols;
    return total_bits / 8 + (total_bits % 8 != 0);
}


isize bit_matrix_elems_count(Bit_Matrix m)
{
    return bit_matrix_byte_count(m) * sizeof(*m.base);
}


u8 bit_matrix_get(Bit_Matrix m, isize row, isize col)
{
    isize bit_offset = m.cols * row + col;
    isize byte_index = bit_offset / (sizeof(*m.base)*8);
    isize bit_index = bit_offset % (sizeof(*m.base)*8);

    u8 result = m.base[byte_index] & (1 << bit_index);
    result >>= bit_index;
    return result;
}


void bit_matrix_set(Bit_Matrix m, isize row, isize col, b8 bit)
{
    isize bit_offset = m.cols * row + col;
    isize byte_index = bit_offset / (sizeof(*m.base)*8);
    isize bit_index = bit_offset % (sizeof(*m.base)*8);
    if (bit) {
        m.base[byte_index] |= (1 << bit_index);
    } else {
        m.base[byte_index] &= ~(1 << bit_index);
    }
}


void bit_matrix_init(Bit_Matrix *m, isize rows, isize cols, Allocator allocator)
{
    m->rows = rows;
    m->cols = cols;

    isize bytes_needed = bit_matrix_byte_count(*m);
    m->base = allocator_alloc(allocator, bytes_needed);
    assert(m->base != NULL);

    for (isize i = 0; i < bytes_needed; i++) {
        m->base[i] = 0;
    }
}


void bit_matrix_print(Bit_Matrix m, bool new_line)
{
    for (isize r = 0; r < m.rows; r++) {
        for (isize c = 0; c < m.cols; c++) {
            u8 val = bit_matrix_get(m, r, c);
            printf("%d ", val);
        }
        printf("\n");
    }
    if (new_line) printf("\n");
}


#endif // BIT_MATRIX_IMPLEMENTATION

#endif // _BIT_MATRIX_H_

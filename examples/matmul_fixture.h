// SPDX-License-Identifier: MIT
#ifndef LAB_MATMUL_FIXTURE_H
#define LAB_MATMUL_FIXTURE_H

#include <stddef.h>

enum { MATRIX_N = 17, MATRIX_COUNT = MATRIX_N * MATRIX_N };

static inline void matrix_inputs(float *a, float *b) {
    for (size_t i = 0; i < MATRIX_COUNT; ++i) {
        a[i] = (float)((int)(i % 11) - 5);
        b[i] = (float)((int)(i % 7) - 3);
    }
}

// Integer-valued FP32 operands keep this fixture exact with or without FMA.
static inline int matrix_matches(const float *a, const float *b, const float *c) {
    for (size_t row = 0; row < MATRIX_N; ++row) {
        for (size_t col = 0; col < MATRIX_N; ++col) {
            float reference = 0;
            for (size_t k = 0; k < MATRIX_N; ++k)
                reference += a[row * MATRIX_N + k] * b[k * MATRIX_N + col];
            if (c[row * MATRIX_N + col] != reference) return 0;
        }
    }
    return 1;
}
#endif

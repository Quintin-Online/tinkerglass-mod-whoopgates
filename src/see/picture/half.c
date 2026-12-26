// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/half.h"

#include <stddef.h>

/* Two rows into one. Without a branch: the compiler makes NEON of it. */
static void row(const uint8_t *restrict a, const uint8_t *restrict b, int n, uint8_t *restrict out) {
    for (int x = 0; x < n; x++) out[x] = (uint8_t)((a[2 * x] + a[2 * x + 1] + b[2 * x] + b[2 * x + 1] + 2) >> 2);
}

void wg_half(const uint8_t *restrict picture, int w, int h, uint8_t *restrict half) {
    for (int y = 0; y < h / 2; y++) row(picture + (size_t)(2 * y) * (size_t)w, picture + (size_t)(2 * y + 1) * (size_t)w, w / 2, half + (size_t)y * (size_t)(w / 2));
}

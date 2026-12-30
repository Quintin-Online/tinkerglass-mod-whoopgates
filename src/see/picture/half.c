// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/half.h"

#include <stddef.h>

/* Without a branch: the compiler makes NEON of it. */
static void row(const uint8_t *restrict from, int n, uint8_t *restrict to) {
    for (int x = 0; x < n; x++) to[x] = (uint8_t)((from[(ptrdiff_t)2 * x] + from[(ptrdiff_t)2 * x + 1] + 1) >> 1);
}

void wg_half(const uint8_t *restrict picture, int stride, int w, int h, uint8_t *restrict half) {
    for (int y = 0; y < h / 2; y++) row(picture + (size_t)(2 * y) * (size_t)stride, w / 2, half + (size_t)y * (size_t)(w / 2));
}

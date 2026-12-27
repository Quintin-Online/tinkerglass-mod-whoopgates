/*
 * over.h — a pixel at a border, and a colour over what is on the canvas.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_OVER_H
#define WHOOPGATES_OVER_H

#include <math.h>
#include <stdint.h>

/* How much of a pixel lies inside something whose border is so far from its middle; less than 0: outside. */
static inline float wg_covered(float border) { return fminf(fmaxf(border + 0.5f, 0), 1); }

/* A pixel after a colour was put over it, straight alpha: 0 to 255. */
static inline uint32_t wg_over(uint32_t px, uint32_t rgb, uint32_t alpha) {
    if (alpha == 255 || !(px >> 24)) return alpha << 24 | rgb;
    const uint32_t under = (px >> 24) * (255 - alpha) / 255, both = alpha + under;
    uint32_t out = both << 24;
    for (int s = 16; s >= 0; s -= 8) out |= ((rgb >> s & 255) * alpha + (px >> s & 255) * under + both / 2) / both << s;
    return out;
}

#endif

/*
 * half.h — a picture at half its size.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HALF_H
#define WHOOPGATES_HALF_H

#include <stdint.h>

/* half: w / 2 x h / 2, each pixel the mean of four; not in the picture's own memory */
void wg_half(const uint8_t *restrict picture, int w, int h, uint8_t *restrict half);

#endif

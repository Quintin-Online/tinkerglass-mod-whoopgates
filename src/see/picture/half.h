/*
 * half.h — a picture at half its size.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HALF_H
#define WHOOPGATES_HALF_H

#include <stdint.h>

/* half: w / 2 x h / 2, each pixel the mean of two beside each other, of every second row. The rows between are not read: in three flights as many markers were found without them.
 * picture: rows of w, stride apart; half is not in its memory */
void wg_half(const uint8_t *restrict picture, int stride, int w, int h, uint8_t *restrict half);

#endif

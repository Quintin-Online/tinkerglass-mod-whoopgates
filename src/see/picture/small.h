/*
 * small.h — the few numbers of a picture that how the camera turned is measured from (see/swing/swing.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SMALL_H
#define WHOOPGATES_SMALL_H

#include <stdint.h>

#define WG_SMALL_W 90           /* so many means of pixels beside each other, */
#define WG_SMALL_H 66           /* in so many rows at most, as far apart as a mean is wide: of 1440 x 1080 pixels every 16th row, but for the last ones */

/* How wide a mean is and how far the rows are apart, pixels: the first one is half of that from the top. rows: how many there are. 0: the picture is too narrow */
int wg_small_step(int w, int h, int *rows);

/* picture: rows of w, stride apart; only the rows that are used are read. small: as many rows of it as there are */
void wg_small(const uint8_t *restrict picture, int stride, int w, int h, uint8_t small[restrict WG_SMALL_W * WG_SMALL_H]);

#endif

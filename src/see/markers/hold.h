/*
 * hold.h — a marker found again in the next pictures by what it looked like when it was read last: in a blurred one it is there,
 * but its number cannot be read.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HOLD_H
#define WHOOPGATES_HOLD_H

#include <stdint.h>

#define WG_HOLD_CELLS 16        /* a side */

/* a part of the picture, from x0, y0 on: rows of w bytes */
typedef struct { const uint8_t *px; int x0, y0, w, h; } wg_part;

/* corner: where it was last, in the whole picture */
typedef struct { int known; double corner[4][2]; int16_t cell[WG_HOLD_CELLS * WG_HOLD_CELLS]; } wg_held;

/* Its number was read, at these corners. */
void wg_hold_keep(wg_held *h, const wg_part *p, const double corner[4][2]);

/* Finds it near x, y, and keeps where. 0, or -1: it is not there. */
int wg_hold_find(wg_held *h, const wg_part *p, double x, double y);

/* How far a marker read at these corners is from where it was last, in its sides. */
double wg_hold_off(const wg_held *h, const double corner[4][2]);

#endif

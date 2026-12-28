/*
 * align.h — the turn of the camera that makes one picture look like the next.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_ALIGN_H
#define WHOOPGATES_ALIGN_H

#include "see/swing/cells.h"

/* Two pictures in cells, the one before and the one now; counts: how much each cell tells, 0 to 1 */
typedef struct { const wg_cells *cells; const float *old, *now, *counts; } wg_pair;

/* off: how much of the picture does not fit, 0 to 1; sure: how far the turn may be wrong by what is left of the difference, radians */
typedef struct { double off, sure; } wg_match;

/* turn: axis times angle, what it does to a point seen from the camera: a first guess in, the best one out. 0, or -1: there is too little in both. */
int wg_align(const wg_pair *p, double turn[3], wg_match *out);

#endif

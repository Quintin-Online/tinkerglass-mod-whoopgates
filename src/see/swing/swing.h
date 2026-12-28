/*
 * swing.h — how the camera turned from one picture to the next, from the whole picture and without a marker.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SWING_H
#define WHOOPGATES_SWING_H

#include <stdint.h>

#include "lens/lens.h"
#include "see/picture/small.h"
#include "see/swing/cells.h"
#include "see/swing/still.h"

/* The picture in coarse and in fine cells: 64 and 32 pixels of 1440 */
enum { WG_COARSE, WG_FINE, WG_LEVELS };
typedef struct {
    wg_cells cells[WG_LEVELS];
    float px[WG_LEVELS][2][WG_CELLS], all[WG_CELLS];            /* of the last picture and the one before; all: the coarse cells count alike, the fine ones as wg_still has it */
    wg_still still;
    int seen, now;              /* whether there was a picture; which of px is the last one's */
    double last[3];             /* the turn between the two pictures before, for each ms; 0: not known */
} wg_swing;

/* lens: for pictures of w x h */
void wg_swing_begin(wg_swing *s, const wg_lens *lens, int w, int h);

/* The next picture, ms after the one before. 0 with the turn between them, axis times angle: what it does to a point seen from the camera. -1: not known. */
int wg_swing_see(wg_swing *s, const uint8_t small[WG_SMALL_W * WG_SMALL_H], double ms, double turn[3]);

#endif

/*
 * still.h — what stands still on the pictures of a camera that turns: texts, not the room.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_STILL_H
#define WHOOPGATES_STILL_H

#include "see/swing/cells.h"

/* mean: what the pictures have in common; still: what of it stands still; counts: how much a cell tells about the room, 0 to 1; way: how far the pictures moved to become that mean, cells */
typedef struct { int w, h; float mean[WG_CELLS], still[WG_CELLS], counts[WG_CELLS]; double way; } wg_still;

void wg_still_begin(wg_still *s, int w, int h);

/* The next picture, without what is known to stand still, and how far it moved since the last, cells. */
void wg_still_learn(wg_still *s, const float *px, double moved);

#endif

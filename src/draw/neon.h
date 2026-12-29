/*
 * neon.h — draws a glowing tube.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NEON_H
#define WHOOPGATES_NEON_H

#include "draw/canvas.h"

typedef struct { double x, y, r; } wg_bead;             /* a point of the tube's middle line and the tube's radius there, pixels */

#define WG_GLOW 4.0                                     /* the glow's radius, in tube radii */

/* Lights the pixels round the line through n beads, of those within, a part of the canvas; closed: and back to the first. A brighter pixel stays. */
void wg_neon_tube(const wg_canvas *c, wg_box within, const wg_bead *bead, int n, int closed, uint32_t rgb);

#endif

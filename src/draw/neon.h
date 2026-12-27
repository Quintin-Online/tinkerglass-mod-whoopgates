/*
 * neon.h — draws a glowing tube, and keeps track of where: only what changed is wiped and shown.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NEON_H
#define WHOOPGATES_NEON_H

#include <stdint.h>

#define WG_TILE 16                                      /* pixels, each way */
#define WG_TILES(length) (((length) + WG_TILE - 1) / WG_TILE)

/* px: w x h, straight alpha, 0xAARRGGBB. tiles: WG_TILES(w) x WG_TILES(h), 1 where something is drawn. */
typedef struct { uint32_t *px; uint8_t *tiles; int w, h; } wg_canvas;
typedef struct { int x0, y0, x1, y1; } wg_box;          /* x1, y1: the first ones outside */
typedef struct { double x, y, r; } wg_bead;             /* a point of the tube's middle line and the tube's radius there, pixels */

#define WG_GLOW 4.0                                     /* the glow's radius, in tube radii */

/* Lights the pixels round the line through n beads, of those within, a part of the canvas; closed: and back to the first. A brighter pixel stays. */
void wg_neon_tube(const wg_canvas *c, wg_box within, const wg_bead *bead, int n, int closed, uint32_t rgb);

/* The next tiles of a w x h canvas, beside each other in a row, that a or b has: their pixels. i: where to look from, then where they end. 0: there are none. */
int wg_tiles_run(const uint8_t *a, const uint8_t *b, int w, int h, int *i, wg_box *out);

/* Something is drawn in row y, from x0 up to x1, the first one outside. */
void wg_canvas_tell(const wg_canvas *c, int y, int x0, int x1);

void wg_canvas_wipe(const wg_canvas *c);

#endif
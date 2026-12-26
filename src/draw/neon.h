/*
 * neon.h — draws a glowing tube, and keeps track of where: only what changed is wiped and shown.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_NEON_H
#define WHOOPGATES_NEON_H

#include <stdint.h>

#define WG_TILE 32                                      /* pixels, each way */
#define WG_TILES(length) (((length) + WG_TILE - 1) / WG_TILE)

/* px: w x h, straight alpha, 0xAARRGGBB. tiles: WG_TILES(w) x WG_TILES(h), 1 where something is drawn. */
typedef struct { uint32_t *px; uint8_t *tiles; int w, h; } wg_canvas;
typedef struct { int x0, y0, x1, y1; } wg_box;          /* x1, y1: the first ones outside */
typedef struct { double x, y, r; } wg_bead;             /* a point of the tube's middle line and the tube's radius there, pixels */

#define WG_GLOW 4.0                                     /* the glow's radius, in tube radii */

/* Lights the pixels round the line through n beads, of those within, a part of the canvas; closed: and back to the first. A brighter pixel stays. */
void wg_neon_tube(const wg_canvas *c, wg_box within, const wg_bead *bead, int n, int closed, uint32_t rgb);

/* the pixels of a w x h canvas's tile i */
static inline wg_box wg_tile(int w, int h, int i) {
    const int x = i % WG_TILES(w) * WG_TILE, y = i / WG_TILES(w) * WG_TILE;
    return (wg_box){ x, y, w - x < WG_TILE ? w : x + WG_TILE, h - y < WG_TILE ? h : y + WG_TILE };
}

void wg_canvas_wipe(const wg_canvas *c);

#endif
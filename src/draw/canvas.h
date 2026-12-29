/*
 * canvas.h — what is drawn on, and where something is on it: only what changed is wiped and shown.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CANVAS_H
#define WHOOPGATES_CANVAS_H

#include <stdint.h>

#define WG_TILE 16                                      /* pixels, each way */
#define WG_TILES(length) (((length) + WG_TILE - 1) / WG_TILE)
#define WG_DRAWN 1                                      /* a tile in which something was drawn for this picture; a higher mark: something is kept in it (wg_canvas_keep) */

/* px: w x h, straight alpha, 0xAARRGGBB. tiles: WG_TILES(w) x WG_TILES(h), 0 where there is nothing. */
typedef struct { uint32_t *px; uint8_t *tiles; int w, h; } wg_canvas;
typedef struct { int x0, y0, x1, y1; } wg_box;          /* x1, y1: the first ones outside */

/* Something is drawn in row y, from x0 up to x1, the first one outside. */
void wg_canvas_tell(const wg_canvas *c, int y, int x0, int x1);

/* The next tiles of a w x h canvas, beside each other in a row, that were drawn in now or are not as they were: their pixels. i: where to look from, then where they end. 0: there are none. */
int wg_tiles_run(const uint8_t *was, const uint8_t *now, int w, int h, int *i, wg_box *out);

/* For the next picture: what is kept stays. */
void wg_canvas_wipe(const wg_canvas *c);

/* What is drawn in the box's tiles is kept from now on. mark: above WG_DRAWN, and another one than what was kept there before; WG_DRAWN: it is not. */
void wg_canvas_keep(const wg_canvas *c, wg_box b, uint8_t mark);

/* Wipes what was drawn in the box for this picture; what is kept stays. */
void wg_canvas_cut(const wg_canvas *c, wg_box b);

/* Wipes what is kept, and nothing else. */
void wg_canvas_drop(const wg_canvas *c);

#endif

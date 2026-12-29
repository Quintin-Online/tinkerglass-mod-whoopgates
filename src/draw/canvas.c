// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/canvas.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

void wg_canvas_tell(const wg_canvas *c, int y, int x0, int x1) {
    memset(c->tiles + (size_t)(y / WG_TILE) * (size_t)WG_TILES(c->w) + x0 / WG_TILE, WG_DRAWN, (size_t)((x1 - 1) / WG_TILE - x0 / WG_TILE) + 1);
}

/* The pixels of n tiles beside each other, from the first on. */
static wg_box pixels_of(int first, int n, int w, int h) {
    const int wide = WG_TILES(w), x = first % wide, y = first / wide;
    return (wg_box){ x * WG_TILE, y * WG_TILE, (int)fmin((x + n) * WG_TILE, w), (int)fmin((y + 1) * WG_TILE, h) };
}

static int is_new(uint8_t was, uint8_t now) { return now == WG_DRAWN || now != was; }

int wg_tiles_run(const uint8_t *was, const uint8_t *now, int w, int h, int *i, wg_box *out) {
    const int wide = WG_TILES(w), n = wide * WG_TILES(h);
    int k = *i;
    while (k < n && !is_new(was[k], now[k])) k++;
    if (k == n) return 0;
    const int first = k, end = (k / wide + 1) * wide;
    while (k < end && is_new(was[k], now[k])) k++;
    *i = k;
    *out = pixels_of(first, k - first, w, h);
    return 1;
}

/* The pixels of tiles beside each other in a row. */
static void clear(const wg_canvas *c, const wg_box *b) {
    for (int y = b->y0; y < b->y1; y++) memset(c->px + (size_t)y * (size_t)c->w + b->x0, 0, (size_t)(b->x1 - b->x0) * sizeof *c->px);
    memset(c->tiles + (size_t)(b->y0 / WG_TILE) * (size_t)WG_TILES(c->w) + b->x0 / WG_TILE, 0, (size_t)WG_TILES(b->x1 - b->x0));
}

void wg_canvas_wipe(const wg_canvas *c) {
    wg_box r;
    for (int i = 0; wg_tiles_run(c->tiles, c->tiles, c->w, c->h, &i, &r);) clear(c, &r);
}

/* What of the box is on the canvas. */
static wg_box within(const wg_canvas *c, wg_box b) { return (wg_box){ (int)fmax(b.x0, 0), (int)fmax(b.y0, 0), (int)fmin(b.x1, c->w), (int)fmin(b.y1, c->h) }; }

void wg_canvas_keep(const wg_canvas *c, wg_box b, uint8_t mark) {
    const wg_box is = within(c, b);
    for (int y = is.y0 / WG_TILE; y < WG_TILES(is.y1); y++) for (int x = is.x0 / WG_TILE; x < WG_TILES(is.x1); x++) {
        uint8_t *tile = c->tiles + (size_t)y * (size_t)WG_TILES(c->w) + x;
        if (*tile) *tile = mark;
    }
}

void wg_canvas_drop(const wg_canvas *c) {
    for (int k = 0; k < WG_TILES(c->w) * WG_TILES(c->h); k++) {
        if (c->tiles[k] <= WG_DRAWN) continue;
        const wg_box b = pixels_of(k, 1, c->w, c->h);
        clear(c, &b);
    }
}

void wg_canvas_cut(const wg_canvas *c, wg_box b) {
    const wg_box is = within(c, b);
    for (int y = is.y0; y < is.y1; y++) {
        const uint8_t *tiles = c->tiles + (size_t)(y / WG_TILE) * (size_t)WG_TILES(c->w);
        for (int x = is.x0, end; x < is.x1; x = end) {
            const int next = (x / WG_TILE + 1) * WG_TILE;
            end = next < is.x1 ? next : is.x1;
            if (tiles[x / WG_TILE] == WG_DRAWN) memset(c->px + (size_t)y * (size_t)c->w + x, 0, (size_t)(end - x) * sizeof *c->px);
        }
    }
}

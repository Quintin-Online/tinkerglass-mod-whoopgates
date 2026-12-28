// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/stamp.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "draw/over.h"

static int empty(const uint32_t *px, int n) {
    uint32_t any = 0;
    for (int i = 0; i < n; i++) any |= px[i];
    return !any;
}

/* A row of the drawing: as it is where the canvas has nothing, which is much faster than pixel by pixel. */
static void put_row(uint32_t *to, const uint32_t *from, int n) {
    if (empty(to, n)) memcpy(to, from, (size_t)n * sizeof *to);
    else for (int i = 0; i < n; i++) to[i] = wg_over(to[i], from[i] & 0xffffff, from[i] >> 24);
}

/* One part of the drawing, on the canvas from x0 up to x1, the first one outside. */
static void put_part(const wg_canvas *c, const wg_canvas *drawing, const wg_box *part, int x, int y) {
    const int x0 = (int)fmax(part->x0 + x, 0), x1 = (int)fmin(part->x1 + x, c->w), y1 = (int)fmin(part->y1 + y, c->h);
    for (int to = (int)fmax(part->y0 + y, 0); to < y1 && x0 < x1; to++) {
        put_row(c->px + (size_t)to * (size_t)c->w + x0, drawing->px + (size_t)(to - y) * (size_t)drawing->w + x0 - x, x1 - x0);
        wg_canvas_tell(c, to, x0, x1);
    }
}

void wg_stamp(const wg_canvas *c, const wg_canvas *drawing, int x, int y) {
    wg_box part;
    for (int i = 0; wg_tiles_run(drawing->tiles, drawing->tiles, drawing->w, drawing->h, &i, &part);) put_part(c, drawing, &part, x, y);
}

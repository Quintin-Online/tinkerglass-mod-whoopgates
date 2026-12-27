// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/letter.h"

#include <math.h>
#include <stddef.h>

/* A colour, its white at that grey. */
static uint32_t shade(uint32_t rgb, uint32_t grey) {
    uint32_t out = 0;
    for (int s = 16; s >= 0; s -= 8) out |= ((rgb >> s & 255) * grey + 127) / 255 << s;
    return out;
}

/* A colour over a pixel, straight alpha: 0 to 255. */
static uint32_t over(uint32_t px, uint32_t rgb, uint32_t alpha) {
    if (alpha == 255 || !(px >> 24)) return alpha << 24 | rgb;
    const uint32_t under = (px >> 24) * (255 - alpha) / 255, both = alpha + under;
    uint32_t out = both << 24;
    for (int s = 16; s >= 0; s -= 8) out |= ((rgb >> s & 255) * alpha + (px >> s & 255) * under + both / 2) / both << s;
    return out;
}

/* A row's pixels x0 to x1 of the canvas, at least one; g: that of the first one */
static void draw_row(const wg_canvas *c, int y, int x0, int x1, const wg_grey *g, uint32_t rgb, uint32_t alpha) {
    uint32_t *px = c->px + (size_t)y * (size_t)c->w;
    for (int x = x0; x < x1; x++, g++) px[x] = over(px[x], shade(rgb, g->grey), (g->alpha * alpha + 127) / 255);
    wg_canvas_tell(c, y, x0, x1);
}

void wg_letter_draw(const wg_canvas *c, wg_box within, char what, const wg_letter *l) {
    const uint32_t alpha = (uint32_t)(255 * l->alpha + 0.5);
    const wg_glyph *g = alpha ? wg_glyph_of(what, l->high) : NULL;
    if (!g) return;
    const int left = (int)lround(l->x - g->w / 2.0), top = (int)lround(l->bottom) + g->foot - g->h;
    for (int row = 0; row < g->h; row++) {
        const int y = top + row, x0 = (int)fmax(left + g->from[row], within.x0), x1 = (int)fmin(left + g->to[row], within.x1);
        if (y >= within.y0 && y < within.y1 && x0 < x1) draw_row(c, y, x0, x1, &g->px[row][x0 - left], l->rgb, alpha);
    }
}

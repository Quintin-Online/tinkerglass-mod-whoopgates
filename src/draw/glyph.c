// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/glyph.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

/* across: units; every one is 12 down. strokes: from point to point; a point is its two numbers, the second one with a for 10, b, c. */
typedef struct { char what; int across; const char *strokes; } character;
#define RING "20 60 82 8a 6c 2c 0a 02 20"
static const character characters[] = {
    { '0', 8, RING },
    { '1', 8, "13 40 4c,1c 7c" },
    { '2', 8, "02 20 60 82 84 0c 8c" },
    { '3', 8, "02 20 60 82 84 66 36,66 88 8a 6c 2c 0a" },
    { '4', 8, "6c 60 08 88" },
    { '5', 8, "80 00 05 65 87 8a 6c 2c 0a" },
    { '6', 8, "82 60 20 02 0a 2c 6c 8a 87 65 25 07" },
    { '7', 8, "00 80 3c" },
    { '8', 8, "20 60 82 84 66 26 04 02 20,26 08 0a 2c 6c 8a 88 66" },
    { '9', 8, "0a 2c 6c 8a 82 60 20 02 05 27 67 85" },
    { 'A', 8, "0c 03 20 60 83 8c,07 87" },
    { 'B', 8, "00 50 72 74 56 06,56 78 7a 5c 0c 00" },
    { 'C', 8, "82 60 20 02 0a 2c 6c 8a" },
    { 'D', 8, "00 50 83 89 5c 0c 00" },
    { 'E', 8, "80 00 0c 8c,06 66" },
    { 'G', 8, "82 60 20 02 0a 2c 6c 8a 87 57" },
    { 'I', 0, "00 0c" },
    { 'K', 8, "00 0c,80 06 8c" },
    { 'L', 8, "00 0c 8c" },
    { 'M', 8, "0c 00 46 80 8c" },
    { 'N', 8, "0c 00 8c 80" },
    { 'O', 8, RING },
    { 'P', 8, "0c 00 60 82 85 67 07" },
    { 'R', 8, "0c 00 60 82 85 67 07,47 8c" },
    { 'S', 8, "82 60 20 02 04 26 66 88 8a 6c 2c 0a" },
    { 'T', 8, "00 80,40 4c" },
    { 'X', 8, "00 8c,80 0c" },
    { '~', 8, "07 25 67 85" },
    { '.', 0, "0b 0c" },
    { ':', 0, "03 04,09 0a" },
    { ' ', 2, "" },
};
#define DOWN 12
#define PIECES 24               /* room for a drawing's; the 8 has 15 */

/* In parts of the height */
#define THICK 0.09              /* half a stroke */
#define EDGE 0.05
#define EDGE_MIN 2.0            /* pixels */
#define SPACE 0.08              /* between two characters */

#define KEPT 96                 /* drawings; the one not used for longest makes room */

typedef struct { float x, y, dx, dy, len2; } stroke;    /* from x, y on */
typedef struct { stroke s[PIECES]; int n; float thick, all; } drawing;          /* thick: half a stroke; all: with its edge */

static const character *character_of(char what) {
    for (size_t i = 0; i < sizeof characters / sizeof *characters; i++) if (characters[i].what == what) return &characters[i];
    return NULL;
}

static int unit(char digit) { return digit >= 'a' ? digit - 'a' + 10 : digit - '0'; }

static double edge_of(int high) { return fmax(EDGE * high, EDGE_MIN); }

static drawing plan(const wg_glyph *g, const character *is) {
    const double thick = THICK * g->high, step = (g->high - 2 * thick) / DOWN;
    const double left = (g->w - step * is->across) / 2, top = g->h - g->foot - g->high + thick;
    drawing d = { .thick = (float)thick, .all = (float)(thick + edge_of(g->high)) };
    float x = 0, y = 0;
    char before = ',';
    for (const char *p = is->strokes; *p; p += p[2] ? 3 : 2) {
        const float to_x = (float)(left + step * unit(p[0])), to_y = (float)(top + step * unit(p[1]));
        if (before == ' ') d.s[d.n++] = (stroke){ x, y, to_x - x, to_y - y, (to_x - x) * (to_x - x) + (to_y - y) * (to_y - y) };
        x = to_x;
        y = to_y;
        before = p[2];
    }
    return d;
}

/* The square of each pixel's distance to the nearest stroke, where the edge can reach. */
static void measure(const drawing *d, int w, int h, float least[WG_GLYPH_H][WG_GLYPH_W]) {
    const float reach = d->all + 1;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) least[y][x] = INFINITY;
    for (int i = 0; i < d->n; i++) {
        const stroke s = d->s[i];
        const int x0 = (int)fmaxf(fminf(s.x, s.x + s.dx) - reach, 0), x1 = (int)fminf(fmaxf(s.x, s.x + s.dx) + reach, (float)w);
        const int y0 = (int)fmaxf(fminf(s.y, s.y + s.dy) - reach, 0), y1 = (int)fminf(fmaxf(s.y, s.y + s.dy) + reach, (float)h);
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
            const float px = (float)x + 0.5f - s.x, py = (float)y + 0.5f - s.y, along = fminf(fmaxf((px * s.dx + py * s.dy) / s.len2, 0), 1);
            const float off_x = px - along * s.dx, off_y = py - along * s.dy;
            least[y][x] = fminf(least[y][x], off_x * off_x + off_y * off_y);
        }
    }
}

/* How much of a pixel lies inside something whose border is so far from its middle. */
static float inside(float border) { return fminf(fmaxf(border + 0.5f, 0), 1); }

/* off: from its middle to the nearest stroke */
static wg_grey pixel(const drawing *d, float off) { return (wg_grey){ (uint8_t)(255 * inside(d->all - off) + 0.5f), (uint8_t)(255 * inside(d->thick - off) + 0.5f) }; }

static int width(const character *is, int high) { return (int)ceil((is->across * (1 - 2 * THICK) / DOWN + 2 * THICK + SPACE) * high + 2 * edge_of(high)); }

static void make(wg_glyph *g, const character *is, int high) {
    const int foot = (int)ceil(edge_of(high));
    *g = (wg_glyph){ .what = is->what, .high = high, .w = width(is, high), .h = high + 2 * foot, .foot = foot };
    const drawing d = plan(g, is);
    static float least[WG_GLYPH_H][WG_GLYPH_W];
    measure(&d, g->w, g->h, least);
    for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) {
        g->px[y][x] = pixel(&d, sqrtf(least[y][x]));
        if (!g->px[y][x].alpha) continue;
        if (!g->to[y]) g->from[y] = (uint8_t)x;
        g->to[y] = (uint8_t)(x + 1);
    }
}

const wg_glyph *wg_glyph_of(char what, int high) {
    static wg_glyph kept[KEPT];
    static unsigned used[KEPT], now;
    int oldest = 0;
    for (int i = 0; i < KEPT; i++) {
        if (kept[i].what == what && kept[i].high == high) { used[i] = ++now; return &kept[i]; }
        if (used[i] < used[oldest]) oldest = i;
    }
    const character *is = character_of(what);
    if (!is || high < 1 || high + 2 * (int)ceil(edge_of(high)) > WG_GLYPH_H) return NULL;
    wg_glyph *g = &kept[oldest];
    used[oldest] = ++now;
    make(g, is, high);
    return g;
}

int wg_glyph_width(char what, int high) {
    const character *is = character_of(what);
    return is ? width(is, high) : 0;
}
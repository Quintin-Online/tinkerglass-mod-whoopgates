// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/glyph.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "draw/flags.h"
#include "draw/font.h"
#include "draw/over.h"

/* In parts of the height */
#define EDGE 0.05
#define EDGE_MIN 2.0            /* pixels */
#define ROUND 0.03              /* a round character reaches so far over the others, above and below */
#define SLANT 0.2               /* to the right, for each pixel up */

#define KEPT 96                 /* drawings; the one not used for longest makes room */

typedef struct { float x, y; } point;
/* For each pixel: the square of its distance to the nearest line, where the edge can reach, and how the lines go round it: 0 outside. */
typedef struct { float least[WG_GLYPH_H][WG_GLYPH_W]; int8_t round[WG_GLYPH_H][WG_GLYPH_W]; } drawing;
/* Where the font's points are in it: from the left end and the line it stands on, pixels a unit; middle: the height that slanting leaves in place */
typedef struct { double left, bottom, scale, slant, middle; } place;

/* A character's lines: round what is white, and round all of it, which is dark elsewhere. In the font's units */
typedef struct { int wide; const int16_t *white, *whole; } ink;

/* 0, or -1: there is no drawing of it. */
static int ink_of(char what, ink *out) {
    const wg_font_char *is = what == WG_FLAGS ? NULL : wg_font_of(what);
    if (what == WG_FLAGS) *out = (ink){ WG_FLAGS_WIDE, wg_flags_white(), wg_flags_whole() };
    else if (is) *out = (ink){ is->wide, is->outline, is->outline };
    return is || what == WG_FLAGS ? 0 : -1;
}

static double edge_of(int high, int style) { return style & WG_EDGED ? fmax(EDGE * high, EDGE_MIN) : 0; }

static int width(const ink *is, int high, int style) { return (int)ceil((double)is->wide * high / WG_FONT_CAP + 2 * edge_of(high, style)); }

static point point_at(const place *p, const int16_t *xy) {
    const double up = xy[1] * p->scale;
    return (point){ (float)(p->left + xy[0] * p->scale + p->slant * (up - p->middle)), (float)(p->bottom - up) };
}

static void near(drawing *d, const wg_glyph *g, point a, point b, float reach) {
    const float dx = b.x - a.x, dy = b.y - a.y, len2 = dx * dx + dy * dy;
    const int x0 = (int)fmaxf(fminf(a.x, b.x) - reach, 0), x1 = (int)fminf(fmaxf(a.x, b.x) + reach + 1, (float)g->w);
    const int y0 = (int)fmaxf(fminf(a.y, b.y) - reach, 0), y1 = (int)fminf(fmaxf(a.y, b.y) + reach + 1, (float)g->h);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        const float px = (float)x + 0.5f - a.x, py = (float)y + 0.5f - a.y, along = fminf(fmaxf((px * dx + py * dy) / len2, 0), 1);
        const float off_x = px - along * dx, off_y = py - along * dy;
        d->least[y][x] = fminf(d->least[y][x], off_x * off_x + off_y * off_y);
    }
}

/* The pixels to the right of a line have it on their left. The first one counts it, by the way it goes; pass_on tells the others. */
static void go_round(drawing *d, const wg_glyph *g, point a, point b) {
    const int down = b.y > a.y, way = down ? 1 : -1;
    const point top = down ? a : b, end = down ? b : a;
    const int y0 = (int)fmaxf(ceilf(top.y - 0.5f), 0), y1 = (int)fminf(ceilf(end.y - 0.5f), (float)g->h);
    for (int y = y0; y < y1; y++) {
        const float at = top.x + (end.x - top.x) * ((float)y + 0.5f - top.y) / (end.y - top.y);
        const int x = (int)fmaxf(ceilf(at - 0.5f), 0);
        if (x < g->w) d->round[y][x] = (int8_t)(d->round[y][x] + way);
    }
}

static void pass_on(drawing *d, const wg_glyph *g) {
    for (int y = 0; y < g->h; y++) for (int x = 1; x < g->w; x++) d->round[y][x] = (int8_t)(d->round[y][x] + d->round[y][x - 1]);
}

static void trace(drawing *d, const wg_glyph *g, const int16_t *outline, const place *p, float reach) {
    for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) d->least[y][x] = INFINITY;
    memset(d->round, 0, sizeof d->round);
    for (const int16_t *line = outline; line[0]; line += 1 + 2 * line[0]) {
        point a = point_at(p, line + 1 + (ptrdiff_t)2 * (line[0] - 1));
        for (int i = 0; i < line[0]; i++) {
            const point b = point_at(p, line + 1 + (ptrdiff_t)2 * i);
            near(d, g, a, b, reach);
            go_round(d, g, a, b);
            a = b;
        }
    }
    pass_on(d, g);
}

/* From a pixel's middle to the nearest line, less than 0 outside. */
static float inside(const drawing *d, int x, int y) {
    const float off = sqrtf(d->least[y][x]);
    return d->round[y][x] ? off : -off;
}

static uint8_t part(float in) { return (uint8_t)(255 * wg_covered(in) + 0.5f); }

static void make(wg_glyph *g, const ink *is) {
    static drawing whole, white;
    const float edge = (float)edge_of(g->high, g->style);
    const double slant = g->style & WG_SLANTED ? SLANT : 0, scale = (double)g->high / WG_FONT_CAP;
    const place at = { (g->w - is->wide * scale) / 2, g->h - g->foot, scale, slant, g->high / 2.0 };
    const drawing *in_white = is->white == is->whole ? &whole : &white;
    trace(&whole, g, is->whole, &at, edge + 1);
    if (in_white == &white) trace(&white, g, is->white, &at, 1);
    for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) {
        g->px[y][x] = (wg_grey){ part(inside(&whole, x, y) + edge), edge > 0 ? part(inside(in_white, x, y)) : 255 };       /* without an edge all of it is white */
        if (!g->px[y][x].alpha) continue;
        if (!g->to[y]) g->from[y] = (uint8_t)x;
        g->to[y] = (uint8_t)(x + 1);
    }
}

/* Without its pixels. */
static wg_glyph size_of(char what, const ink *is, int high, int style) {
    const int foot = (int)ceil(edge_of(high, style) + ROUND * high);
    return (wg_glyph){ .what = what, .high = high, .style = style, .w = width(is, high, style) + (style & WG_SLANTED ? (int)ceil(SLANT * high) : 0), .h = high + 2 * foot, .foot = foot };
}

const wg_glyph *wg_glyph_of(char what, int high, int style) {
    static wg_glyph kept[KEPT];
    static unsigned used[KEPT], now;
    int oldest = 0;
    for (int i = 0; i < KEPT; i++) {
        if (kept[i].what == what && kept[i].high == high && kept[i].style == style) { used[i] = ++now; return &kept[i]; }
        if (used[i] < used[oldest]) oldest = i;
    }
    ink is;
    if (high < 1 || ink_of(what, &is) < 0) return NULL;
    const wg_glyph g = size_of(what, &is, high, style);
    if (g.w > WG_GLYPH_W || g.h > WG_GLYPH_H) return NULL;
    kept[oldest] = g;
    used[oldest] = ++now;
    make(&kept[oldest], &is);
    return &kept[oldest];
}

int wg_glyph_width(char what, int high, int style) {
    ink is;
    return ink_of(what, &is) < 0 ? 0 : width(&is, high, style);
}

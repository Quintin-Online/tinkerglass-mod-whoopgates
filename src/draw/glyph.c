// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/glyph.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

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

static double edge_of(int high, int style) { return style & WG_EDGED ? fmax(EDGE * high, EDGE_MIN) : 0; }

static int width(const wg_font_char *is, int high, int style) { return (int)ceil((double)is->wide * high / WG_FONT_CAP + 2 * edge_of(high, style)); }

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

/* The pixels to the right of a line have it on their left: each counts it, by the way it goes. */
static void go_round(drawing *d, const wg_glyph *g, point a, point b) {
    const int down = b.y > a.y, way = down ? 1 : -1;
    const point top = down ? a : b, end = down ? b : a;
    const int y0 = (int)fmaxf(ceilf(top.y - 0.5f), 0), y1 = (int)fminf(ceilf(end.y - 0.5f), (float)g->h);
    for (int y = y0; y < y1; y++) {
        const float at = top.x + (end.x - top.x) * ((float)y + 0.5f - top.y) / (end.y - top.y);
        for (int x = (int)fmaxf(ceilf(at - 0.5f), 0); x < g->w; x++) d->round[y][x] = (int8_t)(d->round[y][x] + way);
    }
}

static void trace(drawing *d, const wg_glyph *g, const int16_t *outline, const place *p, float reach) {
    for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) d->least[y][x] = INFINITY;
    memset(d->round, 0, sizeof d->round);
    for (const int16_t *line = outline; line[0]; line += 1 + 2 * line[0]) {
        point a = point_at(p, line + 1 + 2 * (line[0] - 1));
        for (int i = 0; i < line[0]; i++) {
            const point b = point_at(p, line + 1 + 2 * i);
            near(d, g, a, b, reach);
            go_round(d, g, a, b);
            a = b;
        }
    }
}

/* in: from its middle to the character's border, less than 0 outside. Without an edge all of it is white. */
static wg_grey pixel(float in, float edge) { return (wg_grey){ (uint8_t)(255 * wg_covered(in + edge) + 0.5f), edge > 0 ? (uint8_t)(255 * wg_covered(in) + 0.5f) : 255 }; }

static void make(wg_glyph *g, const wg_font_char *is) {
    static drawing d;
    const float edge = (float)edge_of(g->high, g->style);
    const double slant = g->style & WG_SLANTED ? SLANT : 0, scale = (double)g->high / WG_FONT_CAP;
    trace(&d, g, is->outline, &(place){ (g->w - is->wide * scale) / 2, g->h - g->foot, scale, slant, g->high / 2.0 }, edge + 1);
    for (int y = 0; y < g->h; y++) for (int x = 0; x < g->w; x++) {
        const float off = sqrtf(d.least[y][x]);
        g->px[y][x] = pixel(d.round[y][x] ? off : -off, edge);
        if (!g->px[y][x].alpha) continue;
        if (!g->to[y]) g->from[y] = (uint8_t)x;
        g->to[y] = (uint8_t)(x + 1);
    }
}

/* Without its pixels. */
static wg_glyph size_of(const wg_font_char *is, int high, int style) {
    const int foot = (int)ceil(edge_of(high, style) + ROUND * high);
    return (wg_glyph){ .what = is->what, .high = high, .style = style, .w = width(is, high, style) + (style & WG_SLANTED ? (int)ceil(SLANT * high) : 0), .h = high + 2 * foot, .foot = foot };
}

const wg_glyph *wg_glyph_of(char what, int high, int style) {
    static wg_glyph kept[KEPT];
    static unsigned used[KEPT], now;
    int oldest = 0;
    for (int i = 0; i < KEPT; i++) {
        if (kept[i].what == what && kept[i].high == high && kept[i].style == style) { used[i] = ++now; return &kept[i]; }
        if (used[i] < used[oldest]) oldest = i;
    }
    const wg_font_char *is = high < 1 ? NULL : wg_font_of(what);
    if (!is) return NULL;
    const wg_glyph g = size_of(is, high, style);
    if (g.w > WG_GLYPH_W || g.h > WG_GLYPH_H) return NULL;
    kept[oldest] = g;
    used[oldest] = ++now;
    make(&kept[oldest], is);
    return &kept[oldest];
}

int wg_glyph_width(char what, int high, int style) {
    const wg_font_char *is = wg_font_of(what);
    return is ? width(is, high, style) : 0;
}

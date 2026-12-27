// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/neon.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "tg_whoopgates_contract.h"

#define SEEN 3.6                /* tube radii: further out the glow is weaker than a step of alpha (make) */
#define STEPS 1024              /* the light from the middle line to the glow's end, by the square of the distance */

#define RUN 64                  /* so many pixels are worked out together */

typedef struct { uint32_t rgb, at[STEPS + 1]; int made; } light;        /* the last one: beyond the glow, dark */

static uint32_t channel(double v) { return (uint32_t)fmin(fmax(v + 0.5, 0), 255); }

/* A light core, the colour at the tube's edge, then the glow, as far as it can be seen. Every channel only falls outwards. */
static void make(light *l, uint32_t rgb) {
    for (int i = 0; i < STEPS; i++) {
        double d = sqrt((i + 0.5) / STEPS) * WG_GLOW, a, white = 0;     /* tube radii */
        if (d < 1) {
            a = 1;
            white = 0.55 * (1 - d * d) * (1 - d * d);
        } else {
            double t = (WG_GLOW - d) / (WG_GLOW - 1);
            a = 0.8 * t * t * t;
            if (d < 1.15) a += (1 - a) * (1.15 - d) / 0.15;             /* a soft edge */
        }
        uint32_t px = channel(a * 255) << 24;
        if (!px) { l->at[i] = 0; continue; }
        for (int s = 16; s >= 0; s -= 8) {
            double c = rgb >> s & 255;
            px |= channel(c + (255 - c) * white) << s;
        }
        l->at[i] = px;
    }
    l->rgb = rgb;
    l->made = 1;
}

/* The brighter one. A solid pixel beats every other; two solid ones: the lighter, channel by channel.
 * Written without a branch, as draw_row() is: so the compiler makes NEON of the loops (-Rpass=loop-vectorize tells). */
static inline uint32_t brighter(uint32_t a, uint32_t b) {
    const uint32_t r = (a & 0xff0000) > (b & 0xff0000) ? a & 0xff0000 : b & 0xff0000, g = (a & 0xff00) > (b & 0xff00) ? a & 0xff00 : b & 0xff00;
    const uint32_t bl = (a & 255) > (b & 255) ? a & 255 : b & 255, one = a > b ? a : b;
    return a >> 24 == b >> 24 ? (a & 0xff000000) | r | g | bl : one;
}

/* narrows from..to to where slope * x + start lies in low..high */
static void narrow(double slope, double start, double low, double high, double *from, double *to) {
    if (fabs(slope) < 1e-9) {
        if (start < low || start > high) *to = *from - 1;
        return;
    }
    double a = (low - start) / slope, b = (high - start) / slope;
    *from = fmax(*from, fmin(a, b));
    *to = fmin(*to, fmax(a, b));
}

/* A straight piece: its direction, its length, its radius at the begin and how much that grows a pixel, and its light; far: the light's steps for a distance of a radius, squared */
typedef struct { float ux, uy, len, r0, dr, far; const uint32_t *light; } straight;

/* A row's pixels x0 to x1; along, off: where x0 is, from the begin along the piece and beside it. */
static void draw_row(uint32_t *row, int x0, int x1, float along, float off, const straight *s) {
    const float ux = s->ux, uy = s->uy, len = s->len, r0 = s->r0, dr = s->dr, far = s->far;
    for (int x = x0; x <= x1; x += RUN) {
        const int n = x1 - x + 1 < RUN ? x1 - x + 1 : RUN;
        const float along0 = along + (float)(x - x0) * ux, off0 = off - (float)(x - x0) * uy;
        int at[RUN];
        uint32_t px[RUN];
        for (int i = 0; i < n; i++) {
            const float to_a = along0 + (float)i * ux, side = off0 - (float)i * uy, low = to_a > 0 ? to_a : 0;
            const float t = low < len ? low : len, past = to_a - t, r = r0 + t * dr, d = (past * past + side * side) * far / (r * r);
            at[i] = (int)(d < STEPS ? d : STEPS);
        }
        for (int i = 0; i < n; i++) px[i] = s->light[at[i]];
        for (int i = 0; i < n; i++) row[x + i] = brighter(row[x + i], px[i]);
    }
}

void wg_canvas_tell(const wg_canvas *c, int y, int x0, int x1) {
    memset(c->tiles + (size_t)(y / WG_TILE) * (size_t)WG_TILES(c->w) + x0 / WG_TILE, 1, (size_t)((x1 - 1) / WG_TILE - x0 / WG_TILE) + 1);
}

/* One straight piece. before, after: how far it is drawn past its ends, where another piece leaves a gap. */
static void piece(const wg_canvas *c, wg_box within, const wg_bead *a, const wg_bead *b, double before, double after, const light *l) {
    const double length = hypot(b->x - a->x, b->y - a->y), wide = fmax(a->r, b->r) * SEEN;
    const double ux = length > 1e-6 ? (b->x - a->x) / length : 1, uy = length > 1e-6 ? (b->y - a->y) / length : 0;
    const double reach_x = wide * fabs(uy) + fmax(before, after) * fabs(ux) + 1, reach_y = wide * fabs(ux) + fmax(before, after) * fabs(uy) + 1;
    const double left = fmax(fmin(a->x, b->x) - reach_x, within.x0), right = fmin(fmax(a->x, b->x) + reach_x, within.x1 - 1);
    const int top = (int)fmax(fmin(a->y, b->y) - reach_y, within.y0), bottom = (int)fmin(fmax(a->y, b->y) + reach_y, within.y1 - 1);
    const straight s = { (float)ux, (float)uy, (float)length, (float)a->r, length > 1e-6 ? (float)((b->r - a->r) / length) : 0, STEPS / (float)(WG_GLOW * WG_GLOW), l->at };
    for (int y = top; y <= bottom; y++) {
        const double py = y - a->y;
        double from = left, to = right;
        narrow(ux, py * uy - a->x * ux, -before, length + after, &from, &to);
        narrow(-uy, py * ux + a->x * uy, -wide, wide, &from, &to);
        if (from > to) continue;
        const int x0 = (int)ceil(from), x1 = (int)to;
        if (x0 > x1) continue;
        draw_row(c->px + (size_t)y * (size_t)c->w, x0, x1, (float)((x0 - a->x) * ux + py * uy), (float)(py * ux - (x0 - a->x) * uy), &s);
        wg_canvas_tell(c, y, x0, x1 + 1);
    }
}

/* how far two pieces that meet in b have to go on for the glow outside the bend */
static double bend(const wg_bead *a, const wg_bead *b, const wg_bead *c) {
    const double wide = b->r * SEEN, x0 = b->x - a->x, y0 = b->y - a->y, x1 = c->x - b->x, y1 = c->y - b->y;
    const double turn = fabs(atan2(x0 * y1 - y0 * x1, x0 * x1 + y0 * y1));
    return turn < M_PI / 2 ? wide * tan(turn / 2) + 1 : wide;
}

/* The light of a colour, made once for each a gate can have. */
static const light *light_of(uint32_t rgb) {
    static light all[TG_GATE_COLOURS_COUNT];
    static int n;
    for (int i = 0; i < TG_GATE_COLOURS_COUNT; i++) if (all[i].made && all[i].rgb == rgb) return &all[i];
    light *l = &all[n++ % TG_GATE_COLOURS_COUNT];
    make(l, rgb);
    return l;
}

void wg_neon_tube(const wg_canvas *c, wg_box within, const wg_bead *bead, int n, int closed, uint32_t rgb) {
    const light *l = light_of(rgb);
    for (int i = 0; i + !closed < n; i++) {
        const wg_bead *a = bead + i, *b = bead + (i + 1) % n;
        double before = i || closed ? bend(bead + (i + n - 1) % n, a, b) : a->r * SEEN;
        double after = i + 2 < n || closed ? bend(a, b, bead + (i + 2) % n) : b->r * SEEN;
        piece(c, within, a, b, before, after, l);
    }
}

int wg_tiles_run(const uint8_t *a, const uint8_t *b, int w, int h, int *i, wg_box *out) {
    const int wide = WG_TILES(w), n = wide * WG_TILES(h);
    int k = *i;
    while (k < n && !(a[k] | b[k])) k++;
    if (k == n) return 0;
    const int first = k, row = k / wide, end = (row + 1) * wide;
    while (k < end && a[k] | b[k]) k++;
    *i = k;
    *out = (wg_box){ (first - row * wide) * WG_TILE, row * WG_TILE, (int)fmin((k - row * wide) * WG_TILE, w), (int)fmin((row + 1) * WG_TILE, h) };
    return 1;
}

void wg_canvas_wipe(const wg_canvas *c) {
    wg_box r;
    for (int i = 0; wg_tiles_run(c->tiles, c->tiles, c->w, c->h, &i, &r);)
        for (int y = r.y0; y < r.y1; y++) memset(c->px + (size_t)y * (size_t)c->w + r.x0, 0, (size_t)(r.x1 - r.x0) * sizeof *c->px);
    memset(c->tiles, 0, (size_t)WG_TILES(c->w) * (size_t)WG_TILES(c->h));
}
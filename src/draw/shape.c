// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/shape.h"

#include <math.h>
#include <string.h>

#define PIECE_MAX 60.0          /* mm: a straight line is drawn in pieces, for a lens that bends it */
#define ROUND 90.0              /* a square's corners, as real gates have them */
#define FOOT 60.0               /* an arch's feet: this high, and as far out */
#define ARC 24                  /* pieces in a half circle */

static void add(wg_shape *s, double x, double y) {
    if (s->n == WG_SHAPE_POINTS) return;
    s->at[s->n][0] = x;
    s->at[s->n++][1] = y;
}

/* to x, y from the last point */
static void line(wg_shape *s, double x, double y) {
    if (!s->n) { add(s, x, y); return; }
    const double *from = s->at[s->n - 1], x0 = from[0], y0 = from[1];
    int pieces = (int)ceil(hypot(x - x0, y - y0) / PIECE_MAX);
    for (int i = 1; i <= pieces; i++) add(s, x0 + (x - x0) * i / pieces, y0 + (y - y0) * i / pieces);
}

/* round x, y from one angle to another, a half circle's pieces for a half circle */
static void arc(wg_shape *s, double x, double y, double r, double from, double to) {
    int pieces = (int)ceil(fabs(to - from) / M_PI * ARC * (r > 2 * ROUND ? 1 : 0.5));
    for (int i = 0; i <= pieces; i++) {
        double a = from + (to - from) * i / pieces;
        if (i) add(s, x + r * cos(a), y + r * sin(a));
        else line(s, x + r * cos(a), y + r * sin(a));
    }
}

/* the last point is the first one again */
static void close_up(wg_shape *s) { s->n--; s->closed = 1; }

/* r: from the middle to the tube's middle line, for all of them */
static void circle(wg_shape *s, double r) {
    arc(s, 0, 0, r, 0, 2 * M_PI);
    close_up(s);
}

static void square(wg_shape *s, double r) {
    const double in = r - ROUND;
    arc(s, in, in, ROUND, 0, M_PI / 2);
    arc(s, -in, in, ROUND, M_PI / 2, M_PI);
    arc(s, -in, -in, ROUND, M_PI, 3 * M_PI / 2);
    arc(s, in, -in, ROUND, 3 * M_PI / 2, 2 * M_PI);
    line(s, r, in);
    close_up(s);
}

/* open at its feet */
static void arch(wg_shape *s, double r) {
    line(s, -r - FOOT, r);
    line(s, -r, r - FOOT);
    arc(s, 0, 0, r, -M_PI, 0);
    line(s, r, r - FOOT);
    line(s, r + FOOT, r);
}

/* n equal sides, flat at the top */
static void sides(wg_shape *s, int n, double r) {
    for (int i = 0; i <= n; i++) {
        const double a = -M_PI / 2 + M_PI / n + 2 * M_PI * i / n, corner = r / cos(M_PI / n);
        line(s, corner * cos(a), corner * sin(a));
    }
    close_up(s);
}
static void hexagon(wg_shape *s, double r) { sides(s, 6, r); }
static void octagon(wg_shape *s, double r) { sides(s, 8, r); }

/* by the contract's names */
static const struct { const char *name; void (*draw)(wg_shape *s, double r); } outlines[] = {
    { "square", square }, { "circle", circle }, { "arch", arch }, { "hexagon", hexagon }, { "octagon", octagon },
};

static void outline(wg_shape *s, const char *name, double r) {
    s->n = s->closed = 0;
    for (size_t i = 0; i < sizeof outlines / sizeof *outlines; i++) if (!strcmp(outlines[i].name, name)) outlines[i].draw(s, r);
}

enum { X, Y };                  /* the places of a point's numbers */

/* From the marker's middle to the edge of the largest paper: along x to the left or right, along y up or down. */
static double edge(int along, int back) {
    static const double wide[] = TG_PAPER_WIDTH_MM, high[] = TG_PAPER_HEIGHT_MM;
    const double up = TG_GATE_MARKER_TOP_MM + TG_GATE_MARKER_MM / 2.0;
    double most = 0;
    for (int i = 0; i < TG_PAPER_WIDTH_MM_COUNT; i++) {
        const double across = wide[i] / 2, down = back ? up : high[i] - up;
        most = fmax(most, along == X ? across : down);
    }
    return most;
}

/* The way from the marker's middle to that of a line that stands off the sheet, to its left or right, above or below it. */
static void off_sheet(const wg_shape *s, const char *side, double by[2]) {
    const int above = !strcmp(side, "above"), along = above || !strcmp(side, "below") ? Y : X;
    const int back = above || !strcmp(side, "left");            /* towards smaller numbers */
    const double clear = edge(along, back) + TG_GATE_CLEAR_MM + TG_GATE_TUBE_MM;
    double least = INFINITY, most = -INFINITY;
    for (int i = 0; i < s->n; i++) {
        least = fmin(least, s->at[i][along]);
        most = fmax(most, s->at[i][along]);
    }
    by[!along] = 0;
    by[along] = back ? -clear - most : clear - least;
}

/* The line round 0, 0, and the way from there to its place. How far the opening's edge is from its middle. */
static double plan(const wg_gate *g, wg_shape *s, double by[2]) {
    static const double opening[] = TG_GATE_OPENINGS_MM;
    const double half = opening[g->pick[WG_SIZE]] / 2;
    outline(s, wg_lists[WG_SHAPE].words[g->pick[WG_SHAPE]], half + TG_GATE_TUBE_MM);
    off_sheet(s, wg_lists[WG_SIDE].words[g->pick[WG_SIDE]], by);
    return half;
}

void wg_shape_make(const wg_gate *g, wg_shape *s) {
    double by[2];
    plan(g, s, by);
    for (int i = 0; i < s->n; i++) for (int k = 0; k < 2; k++) s->at[i][k] += by[k];
}

void wg_shape_opening(const wg_gate *g, double middle[2], double *half) {
    wg_shape s;
    *half = plan(g, &s, middle);
}

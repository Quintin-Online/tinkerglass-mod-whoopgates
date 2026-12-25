// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/draw/shape.h"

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

/* as many equal sides as asked for, flat at the top; the flat sides are r from the middle */
static void sides(wg_shape *s, int n, double r) {
    for (int i = 0; i <= n; i++) {
        double a = -M_PI / 2 + M_PI / n + 2 * M_PI * i / n;
        line(s, r / cos(M_PI / n) * cos(a), r / cos(M_PI / n) * sin(a));
    }
}

/* the last point is the first one again */
static void close_up(wg_shape *s) { s->n--; s->closed = 1; }

static void outline(wg_shape *s, const char *name, double r) {
    if (!strcmp(name, "circle")) {
        arc(s, 0, 0, r, 0, 2 * M_PI);
        close_up(s);
    } else if (!strcmp(name, "square")) {
        double in = r - ROUND;
        for (int i = 0; i < 4; i++) {
            double a = i * M_PI / 2, x = i == 0 || i == 3 ? in : -in, y = i < 2 ? in : -in;
            arc(s, x, y, ROUND, a, a + M_PI / 2);
        }
        line(s, r, in);
        close_up(s);
    } else if (!strcmp(name, "arch")) {
        line(s, -r - FOOT, r);
        line(s, -r, r - FOOT);
        arc(s, 0, 0, r, -M_PI, 0);
        line(s, r, r - FOOT);
        line(s, r + FOOT, r);
    } else {
        sides(s, !strcmp(name, "hexagon") ? 6 : 8, r);
        close_up(s);
    }
}

void wg_shape_make(const wg_gate *g, wg_shape *s) {
    static const double opening[] = TG_GATE_OPENINGS_MM, papers[] = TG_PAPER_WIDTH_MM;
    double sheet = 0, near = INFINITY, far = -INFINITY;
    for (int i = 0; i < TG_PAPER_WIDTH_MM_COUNT; i++) sheet = fmax(sheet, papers[i] / 2);
    s->n = s->closed = 0;
    outline(s, wg_lists[WG_SHAPE].words[g->pick[WG_SHAPE]], opening[g->pick[WG_SIZE]] / 2 + TG_GATE_TUBE_MM);
    for (int i = 0; i < s->n; i++) {
        near = fmin(near, s->at[i][0]);
        far = fmax(far, s->at[i][0]);
    }
    int left = !strcmp(wg_lists[WG_SIDE].words[g->pick[WG_SIDE]], "left");
    double clear = sheet + TG_GATE_CLEAR_MM + TG_GATE_TUBE_MM, by = left ? -clear - far : clear - near;
    for (int i = 0; i < s->n; i++) s->at[i][0] += by;
}

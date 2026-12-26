// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/tubes.h"

#include <math.h>

#include "draw/shape.h"

#define THIN 1.5                /* pixels: a tube far away stays visible */
#define THICK 32.0              /* a tube right before the lens would take the whole picture, and long to draw */

/* A gate's line on the canvas. seen: the points the lens sees, the others have no bead; hidden: the last one it does not see, or -1 */
typedef struct { int n, closed, hidden, seen[WG_SHAPE_POINTS]; wg_bead bead[WG_SHAPE_POINTS]; } line;

static void line_of(const wg_flight *f, const wg_gate *g, const wg_pose *p, int dx, int dy, line *out) {
    const double focal = (f->lens.fx + f->lens.fy) / 2;
    wg_shape s;
    wg_shape_make(g, &s);
    out->n = s.n;
    out->closed = s.closed;
    out->hidden = -1;
    for (int i = 0; i < s.n; i++) {
        double px[2], away;
        out->seen[i] = wg_flight_spot(f, p, s.at[i][0], s.at[i][1], px, &away) == 0;
        if (out->seen[i]) out->bead[i] = (wg_bead){ px[0] + dx, px[1] + dy, fmin(fmax(focal * TG_GATE_TUBE_MM / away, THIN), THICK) };
        else out->hidden = i;
    }
}

/* Only the runs of points that are seen; a closed line starts after a hidden one, so that no run is cut. */
static void draw_runs(const wg_canvas *c, wg_box within, const line *l, uint32_t rgb) {
    wg_bead run[WG_SHAPE_POINTS];
    int n = 0;
    for (int i = 0, first = l->closed ? l->hidden + 1 : 0; i <= l->n; i++) {
        const int at = (first + i) % l->n;
        if (i < l->n && l->seen[at]) { run[n++] = l->bead[at]; continue; }
        if (n > 1) wg_neon_tube(c, within, run, n, 0, rgb);
        n = 0;
    }
}

static void draw_gate(const wg_flight *f, const wg_gate *g, const wg_pose *p, const wg_canvas *c, int dx, int dy) {
    const wg_box picture = { (int)fmax(dx, 0), (int)fmax(dy, 0), (int)fmin(dx + f->w, c->w), (int)fmin(dy + f->h, c->h) };
    line l;
    line_of(f, g, p, dx, dy, &l);
    if (l.hidden < 0) wg_neon_tube(c, picture, l.bead, l.n, l.closed, wg_gate_rgb(g));
    else draw_runs(c, picture, &l, wg_gate_rgb(g));
}

int wg_tubes_draw(const wg_flight *f, int64_t ms, const wg_canvas *c, int dx, int dy) {
    int n = 0;
    for (int k = 0; k < f->n; k++) {
        const int i = f->met[k];
        wg_pose p;
        wg_gate gate;
        if (wg_track_at(&f->track[i], ms, &p) < 0 || wg_gate_of(i + 1, &gate) < 0) continue;
        draw_gate(f, &gate, &p, c, dx, dy);
        n++;
    }
    return n;
}

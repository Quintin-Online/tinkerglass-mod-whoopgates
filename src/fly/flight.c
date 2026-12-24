// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "fly/shape.h"

#define THIN 1.5                /* pixels: a tube far away stays visible */
#define THICK 32.0              /* a tube right before the lens would take the whole picture, and long to draw */
#define SPARE 40                /* pixels round a marker, besides a quarter of its size: how far it can stray from where it is expected */
#define STRAYS 0.3              /* so much more for every ms it was not seen */
#define SPARE_MAX 200           /* and no more than this: also for a marker found some time ago */
#define HINT_MS 300             /* for so long it is looked for where it was found */
#define LATE_MS 100             /* a marker not read for so long may be somewhere else, also when something that looks like it is held */
#define ELSEWHERE 1.0           /* sides of the marker: further than it goes from one picture to the next */
#define HOLD_MS 700             /* the longest a marker was held in the recordings (see/hold.c) */

void wg_flight_begin(wg_flight *f, const wg_lens *lens, int w, int h) {
    memset(f, 0, sizeof *f);
    f->lens = *lens;
    f->widest = wg_lens_widest(lens);
    f->w = w;
    f->h = h;
}

/* A point of the sheet in the picture, and how far it is from the lens. 0, or -1 when the lens does not see it. */
static int spot(const wg_flight *f, const wg_pose *p, double x, double y, double pixel[2], double *away) {
    double point[3];
    wg_pose_point(p, (double[3]){ x, y, 0 }, point);
    if (atan2(hypot(point[0], point[1]), point[2]) > f->widest) return -1;
    wg_lens_pixel(&f->lens, point, pixel);
    *away = sqrt(point[0] * point[0] + point[1] * point[1] + point[2] * point[2]);
    return 0;
}

/* A gate's marker's two poses. The place of its track, or -1. */
static int place(const wg_flight *f, const wg_mark *m, wg_pose found[2], double error[2]) {
    double sheet[4][2];
    if (m->number < 1 || m->number > TG_GATE_MAX) return -1;
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, sheet);
    return wg_pose_find(&f->lens, sheet, m->corner, 4, found, error) < 0 ? -1 : m->number - 1;
}

/* What was held since the marker was read last was something else: it is read too far from there. */
static int misled(const wg_flight *f, const wg_mark *m) {
    const int gate = m->number - 1;
    return gate >= 0 && gate < TG_GATE_MAX && f->track[gate].ms > f->read_ms[gate] && f->held[gate].known && wg_hold_off(&f->held[gate], m->corner) > ELSEWHERE;
}

/* A gate's marker is there. Its place, or -1. */
static int there(wg_flight *f, const wg_mark *m, int64_t ms) {
    wg_pose found[2];
    double error[2];
    const int gate = place(f, m, found, error);
    if (gate >= 0) wg_track_see(&f->track[gate], found, error, ms);
    return gate;
}

void wg_flight_see(wg_flight *f, const wg_mark *marks, int n, int64_t ms) {
    for (int i = 0; i < n; i++) {
        if (misled(f, &marks[i])) f->track[marks[i].number - 1].known = 0;
        const int gate = there(f, &marks[i], ms);
        if (gate < 0) continue;
        f->read_ms[gate] = ms;
        f->hint[gate].known = 0;
    }
}

int wg_flight_part(wg_flight *f, const wg_window *w, const wg_part *p, const wg_mark *marks, int n, int64_t ms) {
    const int gate = w->number - 1;
    wg_held *held = &f->held[gate];
    wg_flight_see(f, marks, n, ms);         /* before what it was held by is replaced */
    int read = 0;
    for (int i = 0; i < n; i++) {
        if (marks[i].number != w->number) continue;
        wg_hold_keep(held, p, marks[i].corner);
        read = 1;
    }
    if (ms == f->read_ms[gate] || ms - f->read_ms[gate] > HOLD_MS || wg_hold_find(held, p, w->x, w->y) < 0) return read;
    wg_mark found = { .number = w->number };
    memcpy(found.corner, held->corner, sizeof found.corner);
    there(f, &found, ms);
    return 0;
}

void wg_flight_hint(wg_flight *f, const wg_mark *marks, int n, int64_t now) {
    for (int i = 0; i < n; i++) {
        wg_pose found[2];
        double error[2];
        int gate = place(f, &marks[i], found, error);
        if (gate >= 0 && (!f->track[gate].known || now - f->read_ms[gate] > LATE_MS)) f->hint[gate] = (wg_track){ .known = 1, .ms = now, .pose = found[0] };
    }
}

/* Where in the picture a marker is, with spare pixels round it. 0, or -1 when it is not there. */
static int window(const wg_flight *f, int number, const wg_pose *p, double spare, wg_window *out) {
    double sheet[4][2], x0 = f->w, y0 = f->h, x1 = 0, y1 = 0, px[2], away;
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, sheet);
    for (int k = 0; k < 4; k++) {
        if (spot(f, p, sheet[k][0], sheet[k][1], px, &away) < 0) return -1;
        x0 = k ? fmin(x0, px[0]) : px[0]; x1 = k ? fmax(x1, px[0]) : px[0];
        y0 = k ? fmin(y0, px[1]) : px[1]; y1 = k ? fmax(y1, px[1]) : px[1];
    }
    if (x1 < 0 || y1 < 0 || x0 >= f->w || y0 >= f->h) return -1;
    const double more = fmax(x1 - x0, y1 - y0) / 4 + spare;
    out->number = number;
    out->x = (x0 + x1) / 2;
    out->y = (y0 + y1) / 2;
    out->box = (wg_box){ (int)fmax(x0 - more, 0), (int)fmax(y0 - more, 0), (int)fmin(x1 + more, f->w), (int)fmin(y1 + more, f->h) };
    return 0;
}

int wg_flight_windows(const wg_flight *f, int64_t ms, wg_window *out, int max) {
    int n = 0;
    for (int i = 0; i < TG_GATE_MAX && n < max; i++) {
        const wg_track *t = &f->track[i], *hint = &f->hint[i];
        wg_pose p;
        /* first where the search read it: what is read there counts, not what only looks like it */
        if (hint->known && ms - hint->ms <= HINT_MS) n += window(f, i + 1, &hint->pose, SPARE_MAX, &out[n]) == 0;
        if (n < max && wg_track_near(t, ms, &p) == 0) n += window(f, i + 1, &p, fmin(SPARE + (double)(ms - t->ms) * STRAYS, SPARE_MAX), &out[n]) == 0;
    }
    return n;
}

static void draw_gate(const wg_flight *f, const wg_gate *g, const wg_pose *p, const wg_canvas *c, int dx, int dy) {
    static const char *const colours[] = TG_GATE_RGB;
    const uint32_t rgb = (uint32_t)strtoul(colours[g->pick[WG_COLOUR]], NULL, 16);
    const double focal = (f->lens.fx + f->lens.fy) / 2;
    const wg_box picture = { (int)fmax(dx, 0), (int)fmax(dy, 0), (int)fmin(dx + f->w, c->w), (int)fmin(dy + f->h, c->h) };
    wg_shape s;
    wg_bead bead[WG_SHAPE_POINTS];
    int seen[WG_SHAPE_POINTS], hidden = -1, n = 0;
    wg_shape_make(g, &s);
    for (int i = 0; i < s.n; i++) {
        double px[2], away;
        seen[i] = spot(f, p, s.at[i][0], s.at[i][1], px, &away) == 0;
        if (seen[i]) bead[i] = (wg_bead){ px[0] + dx, px[1] + dy, fmin(fmax(focal * TG_GATE_TUBE_MM / away, THIN), THICK) };
        else hidden = i;
    }
    if (hidden < 0) {
        wg_neon_tube(c, picture, bead, s.n, s.closed, rgb);
        return;
    }
    /* only the runs of points that are seen; a closed line starts after a hidden one, so that no run is cut */
    wg_bead run[WG_SHAPE_POINTS];
    for (int i = 0, first = s.closed ? hidden + 1 : 0; i <= s.n; i++) {
        int at = (first + i) % s.n;
        if (i < s.n && seen[at]) { run[n++] = bead[at]; continue; }
        if (n > 1) wg_neon_tube(c, picture, run, n, 0, rgb);
        n = 0;
    }
}

int wg_flight_draw(const wg_flight *f, int64_t ms, const wg_canvas *c, int dx, int dy) {
    int n = 0;
    for (int i = 0; i < TG_GATE_MAX; i++) {
        wg_pose p;
        wg_gate gate;
        if (wg_track_at(&f->track[i], ms, &p) < 0 || wg_gate_of(i + 1, &gate) < 0) continue;
        draw_gate(f, &gate, &p, c, dx, dy);
        n++;
    }
    return n;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/flight.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define LATE_MS 100             /* a marker not read for so long may be somewhere else, also when something that looks like it is held */
#define ELSEWHERE 1.0           /* sides of the marker: further than it goes from one picture to the next */
#define ALIKE_MS 700            /* since its number was read: the longest a marker was held by what it looks like in the recordings (see/markers/hold.c). TG_FLY_HOLD_MS is since it was held last */

void wg_flight_begin(wg_flight *f, const wg_lens *lens, int w, int h) {
    memset(f, 0, sizeof *f);
    f->lens = *lens;
    f->widest = wg_lens_widest(lens);
    f->w = w;
    f->h = h;
}

wg_box wg_flight_box(const wg_flight *f, int w, int h, int dx, int dy) {
    return (wg_box){ (int)fmax(dx, 0), (int)fmax(dy, 0), (int)fmin(dx + f->w, w), (int)fmin(dy + f->h, h) };
}

int wg_flight_spot(const wg_flight *f, const wg_pose *p, double x, double y, double pixel[2], double *away) {
    double point[3];
    wg_pose_point(p, (double[3]){ x, y, 0 }, point);
    if (!wg_lens_within(f->widest, point)) return -1;
    wg_lens_pixel(&f->lens, point, pixel);
    *away = sqrt(point[0] * point[0] + point[1] * point[1] + point[2] * point[2]);
    return 0;
}

static int is_gate(int number) { return number >= 1 && number <= TG_GATE_MAX; }

/* A gate's marker's two poses. The place of its track, or -1. */
static int place(const wg_flight *f, const wg_mark *m, wg_pose found[2], double error[2]) {
    double sheet[4][2];
    if (!is_gate(m->number)) return -1;
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, sheet);
    return wg_pose_find(&f->lens, sheet, m->corner, 4, found, error) < 0 ? -1 : m->number - 1;
}

/* What was held since the marker was read last was something else: it is read too far from there. */
static int misled(const wg_flight *f, const wg_mark *m) {
    const int gate = m->number - 1;
    return is_gate(m->number) && f->track[gate].ms > f->read_ms[gate] && f->held[gate].known && wg_hold_off(&f->held[gate], m->corner) > ELSEWHERE;
}

/* The gate's place is in use from now on. */
static void meet(wg_flight *f, int gate) {
    for (int i = 0; i < f->n; i++) if (f->met[i] == gate) return;
    f->met[f->n++] = gate;
}

/* A gate's marker is there. Its place, or -1. */
static int there(wg_flight *f, const wg_mark *m, int64_t ms, int tells_speed) {
    wg_pose found[2];
    double error[2];
    const int gate = place(f, m, found, error);
    if (gate < 0) return -1;
    meet(f, gate);
    wg_track_see(&f->track[gate], found, error, ms, tells_speed);
    return gate;
}

void wg_flight_see(wg_flight *f, const wg_mark *marks, int n, int64_t ms) {
    for (int i = 0; i < n; i++) {
        if (misled(f, &marks[i])) f->track[marks[i].number - 1].known = 0;
        const int gate = there(f, &marks[i], ms, 1);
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
    if (ms == f->read_ms[gate] || ms - f->read_ms[gate] > ALIKE_MS || wg_hold_find(held, p, w->x, w->y) < 0) return read;
    wg_mark found = { .number = w->number };
    memcpy(found.corner, held->corner, sizeof found.corner);
    there(f, &found, ms, !f->swing.fast);
    return 0;
}

/* A gate's marker is being followed. */
static int is_followed(const wg_flight *f, int number, int64_t now) {
    return is_gate(number) && f->track[number - 1].known && now - f->read_ms[number - 1] <= LATE_MS;
}

void wg_flight_hint(wg_flight *f, const wg_mark *marks, int n, int64_t now) {
    for (int i = 0; i < n; i++) {
        wg_pose found[2];
        double error[2];
        const int gate = is_followed(f, marks[i].number, now) ? -1 : place(f, &marks[i], found, error);
        if (gate < 0) continue;
        meet(f, gate);
        f->hint[gate] = (wg_track){ .known = 1, .ms = now, .pose = found[0] };
    }
}

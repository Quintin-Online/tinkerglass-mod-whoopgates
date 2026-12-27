// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/window.h"

#include <math.h>

#define SPARE 40                /* pixels round a marker, besides a quarter of its size: how far it can stray from where it is expected */
#define STRAYS 0.3              /* so much more for every ms it was not seen */
#define SPARE_MAX 200           /* and no more than this: also for a marker found some time ago */
#define HINT_MS 300             /* for so long it is looked for where it was found */

/* Where in the picture a marker is, with spare pixels round it. 0, or -1 when it is not there. */
static int window(const wg_flight *f, int number, const wg_pose *p, double spare, wg_window *out) {
    double sheet[4][2], x0 = f->w, y0 = f->h, x1 = 0, y1 = 0, px[2], away;
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, sheet);
    for (int k = 0; k < 4; k++) {
        if (wg_flight_spot(f, p, sheet[k][0], sheet[k][1], px, &away) < 0) return -1;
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

int wg_windows(const wg_flight *f, int64_t ms, wg_window *out, int max) {
    int n = 0;
    for (int k = 0; k < f->n && n < max; k++) {
        const int i = f->met[k];
        const wg_track *t = &f->track[i], *hint = &f->hint[i];
        wg_pose p;
        /* first where the search read it: what is read there counts, not what only looks like it */
        if (hint->known && ms - hint->ms <= HINT_MS) n += window(f, i + 1, &hint->pose, SPARE_MAX, &out[n]) == 0;
        if (n < max && wg_track_near(t, ms, &p) == 0) n += window(f, i + 1, &p, fmin(SPARE + (double)(ms - t->ms) * STRAYS, SPARE_MAX), &out[n]) == 0;
    }
    return n;
}

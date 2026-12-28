// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/follow.h"

#include "fly/follow/look.h"
#include "fly/follow/turning.h"
#include "fly/follow/window.h"
#include "fly/run/clock.h"

int wg_follow_part(wg_flight *f, const wg_window *w, const wg_part *p, wg_finder *finder, int64_t ms, wg_cost *cost) {
    wg_mark mark[WG_MARKS];
    double at = wg_cost_mark(cost);
    const int found = wg_find(finder, p->px, p->w, p->h, p->w, mark, WG_MARKS);
    at = wg_cost_part(cost, WG_READ, at);
    for (int m = 0; m < found; m++) for (int k = 0; k < 4; k++) { mark[m].corner[k][0] += p->x0; mark[m].corner[k][1] += p->y0; }
    const int read = wg_flight_part(f, w, p, mark, found, ms);
    wg_cost_part(cost, WG_HOLD, at);
    return read;
}

/* How the camera turned since the last picture, for all that is followed. */
static void turn_with(wg_flight *f, wg_swing *swing, wg_panel *panel, const wg_video *v, int64_t ms, wg_cost *cost) {
    uint8_t small[WG_SMALL_W * WG_SMALL_H];
    double turn[3];
    const double from = wg_cost_mark(cost);
    const int known = wg_panel_small(panel, v, small) == 0 && wg_swing_see(swing, small, wg_flight_since(f, ms), turn) == 0;
    wg_flight_turn(f, known ? turn : NULL, ms);
    wg_cost_turn(cost, known, from);
}

void wg_follow(wg_flight *f, wg_swing *swing, wg_panel *panel, const wg_video *v, wg_finder *finder, uint8_t *room, int64_t ms, wg_cost *cost) {
    turn_with(f, swing, panel, v, ms, cost);
    const double from = wg_clock_now(), busy = wg_clock_busy();
    int pixels = 0;
    wg_window look[WG_MARKS];
    int n = wg_windows(f, ms, look, WG_MARKS);
    for (int i = 0; i < n; i++) {
        const wg_box b = look[i].box;
        const int wide = b.x1 - b.x0, high = b.y1 - b.y0;
        const double at = wg_cost_mark(cost);
        if (wide < 1 || high < 1 || wg_panel_copy(panel, v, b.x0, b.y0, wide, high, room, wide) < 0) continue;
        wg_cost_part(cost, WG_COPY_IN, at);
        pixels += wide * high;
        const wg_part part = { room, b.x0, b.y0, wide, high };
        wg_cost_marker(cost, i && look[i - 1].number == look[i].number, wg_follow_part(f, &look[i], &part, finder, ms, cost));
    }
    wg_cost_follow(cost, wg_clock_now() - from, wg_clock_busy() - busy, n, pixels);
}

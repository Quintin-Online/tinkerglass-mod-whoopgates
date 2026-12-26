// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/follow.h"

#include "fly/follow/search.h"
#include "fly/run/clock.h"

void wg_follow(wg_flight *f, wg_panel *panel, const wg_video *v, wg_finder *finder, uint8_t *room, int64_t ms, wg_cost *cost) {
    const double from = wg_clock_now(), busy = wg_clock_busy();
    int pixels = 0;
    wg_window look[WG_MARKS];
    int n = wg_flight_windows(f, ms, look, WG_MARKS);
    for (int i = 0; i < n; i++) {
        const wg_box b = look[i].box;
        const int wide = b.x1 - b.x0, high = b.y1 - b.y0;
        wg_mark mark[WG_MARKS];
        double at = wg_cost_mark(cost);
        if (wide < 1 || high < 1 || wg_panel_copy(panel, v, b.x0, b.y0, wide, high, room, wide) < 0) continue;
        at = wg_cost_part(cost, WG_COPY_IN, at);
        pixels += wide * high;
        int found = wg_find(finder, room, wide, high, wide, mark, WG_MARKS);
        at = wg_cost_part(cost, WG_READ, at);
        for (int m = 0; m < found; m++) for (int k = 0; k < 4; k++) { mark[m].corner[k][0] += b.x0; mark[m].corner[k][1] += b.y0; }
        const wg_part part = { room, b.x0, b.y0, wide, high };
        const int read = wg_flight_part(f, &look[i], &part, mark, found, ms);
        wg_cost_part(cost, WG_HOLD, at);
        wg_cost_marker(cost, i && look[i - 1].number == look[i].number, read);
    }
    wg_cost_follow(cost, wg_clock_now() - from, wg_clock_busy() - busy, n, pixels);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps/heat.h"

int wg_heat_last(const wg_heat *h) { return h->goal > 0 && h->laps == h->goal - 1; }

static void begin(wg_heat *h, double ms) {
    h->laps = 0;
    h->began = ms;
    h->best = 0;
}

/* A lap is done, at ms. */
static void lap_done(wg_heat *h, const wg_times *t, double ms, wg_result *out) {
    h->ended = wg_heat_last(h);
    h->laps++;
    if (t->row) wg_times_shorter(&h->best, t->last);        /* else it is no best one */
    *out = (wg_result){ .total = ms - h->began, .best = h->best };
}

int wg_heat_take(wg_heat *h, const wg_laps *l, int said, wg_result *out) {
    if (said == WG_LAP_STARTED) begin(h, l->started.ms);
    if (said != WG_LAP_DONE) return 0;
    lap_done(h, &l->times, l->started.ms, out);
    return h->ended;
}

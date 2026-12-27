// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps/heat.h"

int wg_heat_last(const wg_heat *h) { return h->goal > 0 && h->laps == h->goal - 1; }

static void begin(wg_heat *h, double ms) {
    h->laps = 0;
    h->began = ms;
}

/* A lap is done, at ms. */
static int lap_done(wg_heat *h, double ms) {
    const int ends = wg_heat_last(h);
    h->laps++;
    h->total = ends ? ms - h->began : 0;
    return ends;
}

int wg_heat_take(wg_heat *h, const wg_laps *l, int said) {
    if (said == WG_LAP_STARTED) begin(h, l->started.ms);
    return said == WG_LAP_DONE && lap_done(h, l->started.ms);
}

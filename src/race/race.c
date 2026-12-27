// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/race.h"

void wg_race_learn(wg_race *r) {
    r->learning = 1;
    r->so_far.n = 0;
}

void wg_race_give_up(wg_race *r) {
    r->learning = 0;
    wg_laps_stop(&r->laps);
}

/* The track is known: the race over it begins. */
static void take_track(wg_race *r) {
    r->route = r->so_far;
    r->laps = (wg_laps){ 0 };
    r->learning = 0;
}

int wg_race_pass(wg_race *r, const wg_pass *p, int64_t ms) {
    const int learned = r->learning && p->verdict == WG_THROUGH && wg_route_learn(&r->so_far, p->number);
    if (learned) take_track(r);
    if (r->learning) return 0;
    const int said = wg_laps_pass(&r->laps, &r->route, p);
    if (said != WG_LAP_NOTHING) { r->said = said; r->said_ms = ms; }
    if (said == WG_LAP_DONE) r->done_ms = ms;
    return learned;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/race.h"

#define GIVEN_UP_MS 30000       /* so long without a gate, the drone has landed or crashed */

void wg_race_learn(wg_race *r) {
    r->learning = 1;
    r->so_far.n = 0;
}

/* The race, or without an end the lap, is over: the first gate begins the next. */
static void stop(wg_race *r) {
    wg_laps_stop(&r->laps);
    r->heat.laps = 0;
}

void wg_race_give_up(wg_race *r) {
    r->learning = 0;
    stop(r);
}

int wg_race_finished(const wg_race *r) { return r->heat.ended && !r->laps.running; }

int wg_race_at_finish(const wg_race *r) { return !r->learning && r->laps.running && wg_heat_last(&r->heat) && wg_laps_all_flown(&r->laps, &r->route); }

/* There has been no race of so many laps yet. */
static void begin_at_one(wg_race *r, int laps) {
    r->heat = (wg_heat){ .goal = laps };
    r->results = (wg_results){ 0 };
}

void wg_race_of(wg_race *r, int laps) {
    if (r->heat.goal == laps) return;
    stop(r);
    begin_at_one(r, laps);
}

void wg_race_wait(wg_race *r, int64_t ms) {
    if (r->laps.running && ms - r->gate_ms > GIVEN_UP_MS) stop(r);
}

/* The track is known. */
static void take_track(wg_race *r) {
    r->route = r->so_far;
    r->laps = (wg_laps){ 0 };
    begin_at_one(r, r->heat.goal);
    r->learning = 0;
}

/* What comes of a pass for the lap and, with the last one, for the race. */
static int fly(wg_race *r, const wg_pass *p) {
    int said = wg_laps_pass(&r->laps, &r->route, p);
    if (wg_heat_last(&r->heat) && said == WG_LAP_NOTHING) said = wg_laps_trust(&r->laps, &r->route, p);
    wg_result is;
    if (!wg_heat_take(&r->heat, &r->laps, said, &is)) return said;
    wg_results_add(&r->results, is);
    stop(r);
    return said;
}

/* It is the finish still, told of twice: not known at first, and then flown through. */
static int finish_again(const wg_race *r, const wg_pass *p) { return wg_race_finished(r) && p->ms - r->laps.started.ms <= WG_AGAIN_MS; }

int wg_race_pass(wg_race *r, const wg_pass *p, int64_t ms) {
    if (r->learning) {
        const int learned = p->verdict == WG_THROUGH && wg_route_learn(&r->so_far, p->number);
        if (learned) take_track(r);
        return learned;
    }
    if (finish_again(r, p)) return 0;
    if (wg_route_find(&r->route, p->number) >= 0) r->gate_ms = ms;
    const int said = fly(r, p);
    if (said != WG_LAP_NOTHING) { r->said = said; r->said_ms = ms; }
    if (said == WG_LAP_DONE) r->done_ms = ms;
    return 0;
}

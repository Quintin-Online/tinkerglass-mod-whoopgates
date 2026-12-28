// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/racing.h"

#include <stddef.h>
#include <stdio.h>

#include "app.h"
#include "race/passes/path.h"
#include "tgc.h"

#define ALL_OPEN_MS 1000        /* so long after its last sight every pass is told (race/passes/pass.c) */

int wg_racing_open(wg_racing *r, const char *folder, int debug) {
    r->debug = debug;
    r->desk = wg_desk_open(folder, &r->race.route);
    return r->desk ? 0 : -1;
}

void wg_racing_begin(wg_racing *r) { wg_pass_begin(&r->passes); }

static void obey_switches(wg_racing *r) {
    wg_desk_switches(r->desk, &r->now);
    wg_race_of(&r->race, r->now.laps);
    if (r->now.learn && !r->race.learning) wg_race_learn(&r->race);
    if (!r->now.learn && r->race.learning) wg_race_give_up(&r->race);
}

#define IN_A_LINE 10            /* sights, so that none is cut off (TG_LIMIT_LOG_LINE) */

/* Where the drone was in the sights a pass is told from, the last one first. */
static void tell_sights(int number, const wg_trail *from_these) {
    const wg_sight *seen[WG_TRAIL];
    const int n = wg_path_sights(from_these, seen);
    for (int from = 0; from < n; from += IN_A_LINE) {
        char text[IN_A_LINE * 40];
        int len = 0;
        for (int i = from; i < n && i < from + IN_A_LINE && len < (int)sizeof text; i++)       /* it is cut off when the numbers are too long */
            len += snprintf(text + len, sizeof text - (size_t)len, "%s%d %.0f %.0f %.0f", i > from ? ", " : "", (int)(seen[0]->ms - seen[i]->ms), seen[i]->at[0], seen[i]->at[1], seen[i]->at[2]);
        tgc_log('I', WG_APP, "AprilTag %d was seen, ms before and mm: %s", number, text);
    }
}

/* The passes known at a time; ms: now */
static void take_passes(wg_racing *r, const wg_flight *f, int64_t known, int64_t ms) {
    wg_pass p;
    while (wg_pass_next(&r->passes, f, known, &p)) {
        tgc_log('I', WG_APP, "AprilTag %d out of view near its gate: %s", p.number, wg_pass_said[p.verdict]);
        if (r->debug && p.verdict != WG_THROUGH) tell_sights(p.number, &r->passes.told);
        if (!wg_race_pass(&r->race, &p, ms)) continue;
        r->now.learn = 0;
        wg_desk_learned(r->desk, &r->race.route);
        tgc_log('I', WG_APP, "the track is learned: %d gates", r->race.route.n);
    }
}

void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r);
    wg_race_wait(&r->race, ms);
    wg_pass_see(&r->passes, f, ms);
    take_passes(r, f, ms, ms);
}

void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r);
    take_passes(r, f, ms + ALL_OPEN_MS, ms);
    if (!r->race.learning) return;
    wg_race_learn(&r->race);        /* only a lap flown in one go is a complete track */
    wg_pass_begin(&r->passes);      /* a gate just flown through is told of again: it is learned anew too */
}

static int next_gate(const wg_race *r) {
    if (r->learning) return -1;
    return r->laps.running ? r->laps.next : 0;
}

int wg_racing_needs_track(const wg_racing *r) { return (r->now.race || r->now.numbers) && !r->race.learning && !r->race.route.n; }

int wg_racing_gates(const wg_racing *r) { return r->race.route.n; }

int wg_racing_signs(const wg_racing *r, wg_signs *out) {
    const wg_race *race = &r->race;
    *out = (wg_signs){ race->learning ? &race->so_far : &race->route, r->now.numbers, next_gate(race), wg_race_at_finish(race) };
    return (out->numbers || out->finish) && out->track->n;
}

int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out) {
    if (!r->now.race && !r->race.learning) return 0;
    wg_board_make(&r->race, ms, out);
    return 1;
}

void wg_racing_close(wg_racing *r) { if (r->desk) wg_desk_close(r->desk); }

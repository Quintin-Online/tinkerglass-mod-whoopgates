// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/racing.h"

#include <stddef.h>

#include "app.h"
#include "tgc.h"

#define ALL_OPEN_MS 1000        /* so long after its last sight every pass is told (race/pass.c) */

int wg_racing_open(wg_racing *r, const char *folder, void (*learn_first)(void)) {
    r->desk = wg_desk_open(folder, &r->race.route, learn_first);
    return r->desk ? 0 : -1;
}

void wg_racing_begin(wg_racing *r) { wg_pass_begin(&r->passes); }

static void obey_switches(wg_racing *r) {
    wg_desk_switches(r->desk, r->on);
    if (r->on[WG_LEARN] && !r->race.learning) wg_race_learn(&r->race);
    if (!r->on[WG_LEARN] && r->race.learning) wg_race_give_up(&r->race);
}

/* The passes known at a time; ms: now */
static void take_passes(wg_racing *r, const wg_flight *f, int64_t known, int64_t ms) {
    wg_pass p;
    while (wg_pass_next(&r->passes, f, known, &p)) {
        tgc_log('I', WG_APP, "AprilTag %d out of view near its gate: %s", p.number, wg_pass_said[p.verdict]);
        if (!wg_race_pass(&r->race, &p, ms)) continue;
        r->on[WG_LEARN] = 0;
        wg_desk_learned(r->desk, &r->race.route);
        tgc_log('I', WG_APP, "the track is learned: %d gates", r->race.route.n);
    }
}

void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r);
    wg_pass_see(&r->passes, f, ms);
    take_passes(r, f, ms, ms);
}

void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r);
    take_passes(r, f, ms + ALL_OPEN_MS, ms);
    wg_laps_stop(&r->race.laps);
    if (r->race.learning) wg_race_learn(&r->race);  /* only a lap flown in one go is a complete track */
    wg_pass_begin(&r->passes);
}

const wg_route *wg_racing_numbers(const wg_racing *r, int *next) {
    const wg_race *race = &r->race;
    const wg_route *route = race->learning ? &race->so_far : &race->route;
    *next = race->learning ? -1 : 0;
    if (race->laps.running && !race->learning) *next = race->laps.next;
    return r->on[WG_NUMBERS] && route->n ? route : NULL;
}

int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out) {
    if (!r->on[WG_TIMER] && !r->race.learning) return 0;
    wg_board_make(&r->race, ms, out);
    return 1;
}

void wg_racing_close(wg_racing *r) { if (r->desk) wg_desk_close(r->desk); }

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/play.h"

#define TOLD_MS 1500            /* so long after the time is up the gates flown in it are known, but for a very slow one */

#define AGAIN_MS 3000           /* so long the result is to be seen before a flight through the first gate begins the next game */

static int is_over(const wg_play *p, int64_t ms) { return p->timed.go && wg_timed_left(&p->timed, ms) <= 0; }

static int take_record(const wg_play *p, int *record) {
    if (p->gates <= *record) return 0;
    *record = p->gates;
    return 1;
}

static void begin(wg_play *p, int chased, int64_t ms) {
    wg_timed_begin(&p->timed, ms);
    wg_chase_begin(&p->chase, chased, (unsigned)ms);
}

static void clear(wg_play *p) { *p = (wg_play){ .timed.length = p->timed.length, .results = p->results }; }

static void leave(wg_play *p, int64_t ms) {
    if (is_over(p, ms)) p->done = 1;
    else clear(p);
}

/* It was played to the end, and the next one can begin. As wg_play_wait. */
static int finish(wg_play *p, int *record) {
    const int beaten = take_record(p, record);         /* the last gates may not have been sure to be told before */
    wg_results_add(&p->results, (wg_result){ .gates = p->gates });
    clear(p);
    return beaten;
}

int wg_play_wait(wg_play *p, int ready, int chased, int64_t length, int64_t ms, int *record) {
    p->timed.length = length;
    const int late = ready && p->done && finish(p, record);
    if (!ready) leave(p, ms);
    else if (!p->timed.go) begin(p, chased, ms);
    if (!is_over(p, ms - TOLD_MS) || !take_record(p, record)) return late;
    p->beaten = 1;
    p->beaten_ms = ms;
    return 1;
}

int wg_play_end(wg_play *p, int64_t ms, int *record) {
    const int beaten = is_over(p, ms) && take_record(p, record);
    *p = (wg_play){ 0 };
    return beaten;
}

int wg_play_next(const wg_play *p, int64_t ms) { return p->chase.gates && wg_timed_left(&p->timed, ms) > 0 ? p->chase.now : -1; }

int wg_play_again(const wg_play *p, int64_t ms) { return is_over(p, ms - AGAIN_MS); }

int wg_play_asks(const wg_play *p, int64_t ms) { return wg_timed_over(&p->timed, ms - AGAIN_MS); }

/* One flight through a gate, told twice: as the race knows it (race.c, finish_again). */
static int is_again(const wg_play *p, const wg_pass *pass) { return p->gates && pass->number == p->last.number && pass->ms - p->last.ms <= WG_AGAIN_MS; }

void wg_play_pass(wg_play *p, const wg_route *track, const wg_pass *pass) {
    const int place = wg_route_find(track, pass->number);
    if (pass->verdict != WG_THROUGH || place < 0) return;
    if (!place && wg_play_again(p, (int64_t)pass->ms)) p->done = 1;
    if (!wg_timed_has(&p->timed, pass->ms) || !wg_chase_wants(&p->chase, place) || is_again(p, pass)) return;
    p->gates++;
    p->last = *pass;
    wg_chase_next(&p->chase);
}

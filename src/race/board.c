// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/board.h"

#include <string.h>

#define LIT_MS 2000             /* a last lap that is the best and a missed gate are told so long */

static void tell_news(const wg_race *r, int64_t ms, wg_board *b) {
    if (r->laps.times.beaten && wg_told_yet(r->done_ms, ms, WG_NEWS_MS)) wg_tell(&b->news, "NEW BEST LAP", WG_GOOD);
}

/* Of a race with an end its own laps count, else all since the track was learned or loaded. */
static int lap_flown(const wg_race *r) { return (r->heat.goal ? r->heat.laps : r->laps.times.laps) + 1; }

static void tell_finish(const wg_race *r, wg_board *b) {
    wg_tell(&b->item[WG_LAP], "FINISH", WG_PLAIN);
    wg_tell_time(&b->item[WG_TIME], "TIME", wg_results_of(&r->results, r->results.flown)->total, WG_PLAIN);
}

static void tell_lap(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_laps *l = &r->laps;
    const int missed = l->running && r->said == WG_LAP_MISSED && wg_told_yet(r->said_ms, ms, LIT_MS);
    wg_tell_count(&b->item[WG_LAP], "LAP", lap_flown(r), WG_PLAIN);
    wg_tell_clock(&b->item[WG_TIME], "TIME", l->running ? ((double)ms - l->started.ms) / 10 : 0);
    wg_tell_count(&b->item[WG_NEXT], missed ? "MISSED" : "NEXT", l->running ? l->next + 1 : 1, missed ? WG_BAD : WG_PLAIN);
}

static void tell_times(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_times *t = &r->laps.times;
    const int best = wg_told_yet(r->done_ms, ms, LIT_MS) && t->last == t->best;
    wg_tell_time(&b->item[WG_LAST], "LAST", t->last, best ? WG_GOOD : WG_PLAIN);
    wg_tell_time(&b->item[WG_BEST], "BEST", t->best, WG_GOOD);
    wg_tell_time(&b->item[WG_BEST3], "BEST 3", t->best3, WG_PLAIN);
}

static void tell_raced(int race, const wg_result *is, wg_raced *out) {
    wg_tell_count(&out->race, "RACE", race, WG_PLAIN);
    wg_tell_time(&out->total, "TOTAL", is->total, WG_PLAIN);
    wg_tell_time(&out->best, "BEST LAP", is->best, WG_PLAIN);
    out->rows = 2;
}

_Static_assert(WG_RESULTS > WG_RACED, "the races told, and the one whose finish is");
static void tell_races(const wg_race *r, wg_board *b) {
    const int last = r->results.flown - wg_race_finished(r), first = wg_results_first(last, WG_RACED);
    for (int race = first; race <= last; race++) tell_raced(race, wg_results_of(&r->results, race), &b->raced[race - first]);
}

void wg_board_make(const wg_race *r, int64_t ms, wg_board *out) {
    memset(out, 0, sizeof *out);
    if (r->learning) { wg_tell_count(&out->item[WG_LAP], "LEARNING", r->so_far.n, WG_PLAIN); return; }
    if (!r->route.n) { wg_tell(&out->item[WG_LAP], "NO TRACK", WG_PLAIN); return; }
    if (wg_race_finished(r)) tell_finish(r, out);
    else tell_lap(r, ms, out);
    tell_times(r, ms, out);
    tell_races(r, out);
    tell_news(r, ms, out);
}

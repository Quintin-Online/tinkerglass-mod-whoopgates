// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/board.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define LIT_MS 2000             /* a last lap that is the best and a missed gate are told so long */
#define NEWS_MS 3000
#define LONGEST 599999.0        /* hundredths of a second: 99:59.99 */

static void tell(wg_told *t, const char *label, int tone) {
    snprintf(t->label, sizeof t->label, "%s", label);
    t->tone = tone;
}
static void tell_count(wg_told *t, const char *label, int count, int tone) {
    tell(t, label, tone);
    snprintf(t->value, sizeof t->value, "%d", count);
}

/* hundredths of a second; minutes only when there are any */
static void write_time(wg_told *t, double hundredths) {
    const unsigned all = (unsigned)fmin(fmax(hundredths, 0), LONGEST), min = all / 6000 % 100;
    if (min) snprintf(t->value, sizeof t->value, "%u:%02u.%02u", min, all / 100 % 60, all % 100);
    else snprintf(t->value, sizeof t->value, "%u.%02u", all / 100, all % 100);
}

/* A lap's time, ms. */
static void tell_time(wg_told *t, const char *label, double ms, int tone) {
    if (ms <= 0) return;
    tell(t, label, tone);
    write_time(t, round(ms / 10));
}

static int recent(int64_t since, int64_t ms, int64_t so_long) { return ms - since < so_long; }

static void tell_news(const wg_race *r, int64_t ms, wg_board *b) {
    if (r->laps.times.beaten && recent(r->done_ms, ms, NEWS_MS)) tell(&b->news, "NEW BEST LAP", WG_GOOD);
}

/* Of a race with an end its own laps count, else all since the track was learned or loaded. */
static int lap_flown(const wg_race *r) { return (r->heat.goal ? r->heat.laps : r->laps.times.laps) + 1; }

static void tell_finish(const wg_race *r, wg_board *b) {
    tell(&b->item[WG_LAP], "FINISH", WG_PLAIN);
    tell_time(&b->item[WG_TIME], "TIME", wg_results_of(&r->results, r->results.flown)->total, WG_PLAIN);
}

static void tell_lap(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_laps *l = &r->laps;
    const int missed = l->running && r->said == WG_LAP_MISSED && recent(r->said_ms, ms, LIT_MS);
    tell_count(&b->item[WG_LAP], "LAP", lap_flown(r), WG_PLAIN);
    tell(&b->item[WG_TIME], "TIME", WG_PLAIN);
    write_time(&b->item[WG_TIME], l->running ? ((double)ms - l->started.ms) / 10 : 0);
    tell_count(&b->item[WG_NEXT], missed ? "MISSED" : "NEXT", l->running ? l->next + 1 : 1, missed ? WG_BAD : WG_PLAIN);
}

static void tell_times(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_times *t = &r->laps.times;
    const int best = recent(r->done_ms, ms, LIT_MS) && t->last == t->best;
    tell_time(&b->item[WG_LAST], "LAST", t->last, best ? WG_GOOD : WG_PLAIN);
    tell_time(&b->item[WG_BEST], "BEST", t->best, WG_GOOD);
    tell_time(&b->item[WG_BEST3], "BEST 3", t->best3, WG_PLAIN);
}

static void tell_raced(int race, const wg_result *is, wg_raced *out) {
    tell_count(&out->race, "RACE", race, WG_PLAIN);
    tell_time(&out->total, "TOTAL", is->total, WG_PLAIN);
    tell_time(&out->best, "BEST LAP", is->best, WG_PLAIN);
}

_Static_assert(WG_RESULTS > WG_RACED, "the races told, and the one whose finish is");
static void tell_races(const wg_race *r, wg_board *b) {
    const int last = r->results.flown - wg_race_finished(r), first = last > WG_RACED ? last - WG_RACED + 1 : 1;
    for (int race = first; race <= last; race++) tell_raced(race, wg_results_of(&r->results, race), &b->raced[race - first]);
}

void wg_board_make(const wg_race *r, int64_t ms, wg_board *out) {
    memset(out, 0, sizeof *out);
    if (r->learning) { tell_count(&out->item[WG_LAP], "LEARNING", r->so_far.n, WG_PLAIN); return; }
    if (!r->route.n) { tell(&out->item[WG_LAP], "NO TRACK", WG_PLAIN); return; }
    if (wg_race_finished(r)) tell_finish(r, out);
    else tell_lap(r, ms, out);
    tell_times(r, ms, out);
    tell_races(r, out);
    tell_news(r, ms, out);
}

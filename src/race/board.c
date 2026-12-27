// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/board.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define LIT_MS 2000             /* a best time and a missed gate are told so long */
#define LONGEST 599999.0        /* hundredths of a second: 99:59.99 */

static void tell(wg_told *t, const char *label, int tone) {
    snprintf(t->label, sizeof t->label, "%s", label);
    t->tone = tone;
}
static void tell_count(wg_told *t, const char *label, int count, int tone) {
    tell(t, label, tone);
    snprintf(t->value, sizeof t->value, "%d", count);
}

/* s: a time; minutes only when there are any. digits: 1 or 2 after the point */
static void write_time(wg_told *t, const char *sign, double s, int digits) {
    const unsigned all = (unsigned)fmin(fmax(s, 0) * 100 + 0.5, LONGEST), min = all / 6000 % 100;
    if (min) snprintf(t->value, sizeof t->value, "%s%u:%02u.%02u", sign, min, all / 100 % 60, all % 100);
    else snprintf(t->value, sizeof t->value, "%s%02u.%02u", sign, all / 100 % 60, all % 100);
    t->value[strlen(t->value) - (size_t)(2 - digits)] = 0;
}

/* A lap's time; one that is not exact with a digit less. */
static void tell_time(wg_told *t, const char *label, const wg_time *time, int tone) {
    if (time->ms <= 0) return;
    tell(t, label, tone);
    if (time->read) write_time(t, "", time->ms / 1000, 2);
    else write_time(t, "~", round(time->ms / 100) / 10, 1);
}

static int lit(int64_t since, int64_t ms) { return ms - since < LIT_MS; }

static void tell_lap(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_laps *l = &r->laps;
    const int missed = l->running && r->said == WG_LAP_MISSED && lit(r->said_ms, ms);
    tell_count(&b->item[WG_LAP], "LAP", l->times.laps + 1, WG_PLAIN);
    tell(&b->item[WG_TIME], "TIME", WG_PLAIN);
    write_time(&b->item[WG_TIME], "", l->running ? floor(((double)ms - l->started.ms) / 100) / 10 : 0, 1);
    tell_count(&b->item[WG_NEXT], missed ? "MISSED" : "NEXT", l->running ? l->next + 1 : 1, missed ? WG_BAD : WG_PLAIN);
}

static void tell_times(const wg_race *r, int64_t ms, wg_board *b) {
    const wg_times *t = &r->laps.times;
    const int best = lit(r->done_ms, ms) && t->last.ms == t->best.ms;
    tell_time(&b->item[WG_LAST], "LAST", &t->last, best ? WG_GOOD : WG_PLAIN);
    tell_time(&b->item[WG_BEST], "BEST", &t->best, WG_PLAIN);
    tell_time(&b->item[WG_BEST3], "BEST 3", &t->best3, WG_PLAIN);
}

void wg_board_make(const wg_race *r, int64_t ms, wg_board *out) {
    memset(out, 0, sizeof *out);
    if (r->learning) { tell_count(&out->item[WG_LAP], "LEARNING", r->so_far.n, WG_PLAIN); return; }
    if (!r->route.n) { tell(&out->item[WG_LAP], "NO TRACK", WG_PLAIN); return; }
    tell_lap(r, ms, out);
    tell_times(r, ms, out);
}
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/times.h"

static void keep_best(wg_time *best, wg_time t) { if (best->ms <= 0 || t.ms < best->ms) *best = t; }

static void compare(wg_times *t, wg_time lap) {
    const wg_time *b = t->before;
    keep_best(&t->best, lap);
    if (t->row >= 2) keep_best(&t->best3, (wg_time){ b[0].ms + b[1].ms + lap.ms, b[0].read && lap.read });      /* where the one between begins and ends, the others end and begin */
    t->before[0] = b[1];
    t->before[1] = lap;
    t->row++;
}

void wg_times_add(wg_times *t, wg_time lap, int sure) {
    t->last = lap;
    t->laps++;
    if (sure) compare(t, lap);
    else wg_times_break(t);
}

void wg_times_break(wg_times *t) { t->row = 0; }

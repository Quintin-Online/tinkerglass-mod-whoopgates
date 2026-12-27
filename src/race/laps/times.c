// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps/times.h"

static void keep_best(double *best, double t) { if (*best <= 0 || t < *best) *best = t; }

static void compare(wg_times *t, double lap) {
    double *b = t->before;
    keep_best(&t->best, lap);
    if (t->row >= 2) keep_best(&t->best3, b[0] + b[1] + lap);
    b[0] = b[1];
    b[1] = lap;
    t->row++;
}

void wg_times_add(wg_times *t, double lap, int sure) {
    t->last = lap;
    t->laps++;
    if (sure) compare(t, lap);
    else wg_times_break(t);
}

void wg_times_break(wg_times *t) { t->row = 0; }

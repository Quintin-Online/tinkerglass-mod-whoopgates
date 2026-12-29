// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps/times.h"

void wg_times_shorter(double *best, double lap) { if (*best <= 0 || lap < *best) *best = lap; }

static void compare(wg_times *t, double lap) {
    double *b = t->before;
    wg_times_shorter(&t->best, lap);
    if (t->row >= 2) wg_times_shorter(&t->best3, b[0] + b[1] + lap);
    b[0] = b[1];
    b[1] = lap;
    t->row++;
}

void wg_times_add(wg_times *t, double lap, int sure) {
    t->beaten = sure && lap < t->best;
    t->last = lap;
    t->laps++;
    if (sure) compare(t, lap);
    else wg_times_break(t);
}

void wg_times_break(wg_times *t) { t->row = 0; }

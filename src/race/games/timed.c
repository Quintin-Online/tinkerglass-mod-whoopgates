// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/timed.h"

#include <math.h>

#define CALL_MS INT64_C(1000)   /* each is called out for so long */
#define CALLS 3                 /* before GO */

void wg_timed_wait(wg_timed *t, int ready, int64_t ms) {
    if (!ready) t->go = 0;
    else if (!t->go) t->go = ms + CALLS * CALL_MS;
}

int wg_timed_calls(const wg_timed *t, int64_t ms) {
    if (!t->go || ms - t->go >= CALL_MS) return WG_TIMED_SILENT;
    return ms < t->go ? (int)((t->go - ms - 1) / CALL_MS) + 1 : WG_TIMED_GO;
}

double wg_timed_left(const wg_timed *t, int64_t ms) { return t->go ? fmin(fmax((double)(t->go + WG_TIMED_MS - ms), 0), WG_TIMED_MS) : WG_TIMED_MS; }

int wg_timed_has(const wg_timed *t, double ms) { return t->go && ms >= (double)t->go && ms < (double)(t->go + WG_TIMED_MS); }

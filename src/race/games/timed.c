// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/timed.h"

#include <math.h>

#define CALL_MS INT64_C(1000)   /* each is called out for so long */
#define CALLS 3                 /* before GO */

void wg_timed_begin(wg_timed *t, int64_t ms) { t->go = ms + CALLS * CALL_MS; }

int wg_timed_calls(const wg_timed *t, int64_t ms) {
    if (!t->go || ms - t->go >= CALL_MS) return WG_TIMED_SILENT;
    return ms < t->go ? (int)((t->go - ms - 1) / CALL_MS) + 1 : WG_TIMED_GO;
}

int wg_timed_over(const wg_timed *t, int64_t ms) { return t->go && ms >= t->go + t->length && ms < t->go + t->length + CALL_MS; }

double wg_timed_left(const wg_timed *t, int64_t ms) { return t->go ? fmin(fmax((double)(t->go + t->length - ms), 0), (double)t->length) : (double)t->length; }

int wg_timed_has(const wg_timed *t, double ms) { return t->go && ms >= (double)t->go && ms < (double)(t->go + t->length); }

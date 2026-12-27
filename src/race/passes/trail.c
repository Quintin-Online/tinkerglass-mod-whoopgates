// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/passes/trail.h"

#include <math.h>
#include <stddef.h>

#include "see/markers/pose.h"

void wg_trail_add(wg_trail *t, const wg_sight *s) { t->sight[t->n++ % WG_TRAIL] = *s; }

double wg_sight_away(const wg_sight *s) { return sqrt(wg_dot(s->at, s->at)); }

const wg_sight *wg_trail_back(const wg_trail *t, int before) {
    return before < 0 || before >= WG_TRAIL || before >= t->n ? NULL : &t->sight[(t->n - 1 - before) % WG_TRAIL];
}

int wg_trail_between(const wg_trail *t, int64_t from, int64_t to, const wg_sight *out[WG_TRAIL]) {
    int n = 0;
    const wg_sight *s;
    for (int i = 0; (s = wg_trail_back(t, i)); i++) if (s->ms >= from && s->ms <= to) out[n++] = s;
    return n;
}

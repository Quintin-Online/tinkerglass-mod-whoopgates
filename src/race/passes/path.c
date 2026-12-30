// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/passes/path.h"

#include "race/passes/straight.h"

/* Chosen on two flights over the same three gates, analog and digital, 2026-12-26: 139 times a marker went out of view within about 2.5 m, 72 of them
 * flown at. With these and pass.c's 69 of the 72 are found, and none of the 67 others is taken for one. */
#define LAST_MS 500             /* the sights that say how it flies */
#define TRUST 0.5               /* so much of its way sideways and in height is taken on: read from a flat marker it is mostly noise */
#define AHEAD_MS 1200           /* the longest way without a sight */

int wg_path_sights(const wg_trail *t, const wg_sight *out[WG_TRAIL]) {
    const wg_sight *last = wg_trail_back(t, 0);
    return last ? wg_trail_between(t, last->ms - LAST_MS, last->ms, out) : 0;
}

int wg_path_end(const wg_trail *t, double at[2]) {
    const wg_sight *seen[WG_TRAIL];
    double ms[WG_TRAIL] = { 0 }, v[3][WG_TRAIL] = { 0 };
    wg_straight way[3];
    const int n = wg_path_sights(t, seen);
    for (int i = 0; i < n; i++) {
        ms[i] = (double)(seen[i]->ms - seen[0]->ms);
        for (int k = 0; k < 3; k++) v[k][i] = seen[i]->at[k];
    }
    for (int k = 0; k < 3; k++) if (wg_straight_fit(ms, v[k], n, &way[k]) < 0) return -1;
    if (way[2].speed <= 0) return -1;
    const double ahead = -way[2].at / way[2].speed;
    if (ahead > AHEAD_MS) return -1;
    for (int k = 0; k < 2; k++) at[k] = way[k].at + TRUST * way[k].speed * ahead;
    return 0;
}

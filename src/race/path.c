// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/path.h"

#include <math.h>

/* Chosen on two flights over the same three gates, analog and digital, 2026-12-26: 139 times a marker went out of view within about 2.5 m, 72 of them
 * flown at. With these and pass.c's 69 of the 72 are found, and none of the 67 others is taken for one. */
#define LAST_MS 500             /* the sights that say how it flies */
#define SIGHTS_MIN 5
#define TRUST 0.5               /* so much of its way sideways and in height is taken on: read from a flat marker it is mostly noise */
#define AHEAD_MS 1200           /* the longest way without a sight */
#define ROUNDS 12
#define GOOD 10.0               /* mm: nearer to the line than this, a sight counts in full */

typedef struct { double at, speed; } line;      /* at the last sight, and a ms */

/* The straight line through one of the places' numbers, by weight. 0, or -1: they are all of one time. */
static int weigh(const double *ms, const double *v, const double *weight, int n, line *out) {
    double w = 0, t = 0, y = 0, tt = 0, ty = 0;
    for (int i = 0; i < n; i++) {
        w += weight[i];
        t += weight[i] * ms[i];
        y += weight[i] * v[i];
        tt += weight[i] * ms[i] * ms[i];
        ty += weight[i] * ms[i] * v[i];
    }
    const double apart = w * tt - t * t;
    if (!(apart > 1e-9 * w * w)) return -1;
    out->speed = (w * ty - t * y) / apart;
    out->at = (y - out->speed * t) / w;
    return 0;
}

/* The same with the least sum of distances: some sights are far off, and a line of least squares would follow them. */
static int settle(const double *ms, const double *v, int n, line *out) {
    double weight[WG_TRAIL];
    for (int i = 0; i < n; i++) weight[i] = 1;
    for (int k = 0; k < ROUNDS; k++) {
        if (weigh(ms, v, weight, n, out) < 0) return -1;
        for (int i = 0; i < n; i++) weight[i] = 1 / fmax(fabs(v[i] - out->at - out->speed * ms[i]), GOOD);
    }
    return 0;
}

/* The last sights, their times from the last one's on. How many. */
static int last_sights(const wg_trail *t, double ms[WG_TRAIL], double at[3][WG_TRAIL]) {
    int n = 0;
    for (const wg_sight *last = wg_trail_back(t, 0), *s = last; s && last->ms - s->ms <= LAST_MS; s = wg_trail_back(t, ++n)) {
        ms[n] = (double)(s->ms - last->ms);
        for (int k = 0; k < 3; k++) at[k][n] = s->at[k];
    }
    return n;
}

int wg_path_end(const wg_trail *t, double at[2]) {
    double ms[WG_TRAIL], v[3][WG_TRAIL];
    line way[3];
    const int n = last_sights(t, ms, v);
    if (n < SIGHTS_MIN) return -1;
    for (int k = 0; k < 3; k++) if (settle(ms, v[k], n, &way[k]) < 0) return -1;
    if (way[2].speed <= 0) return -1;
    const double ahead = -way[2].at / way[2].speed;
    if (ahead > AHEAD_MS) return -1;
    for (int k = 0; k < 2; k++) at[k] = way[k].at + TRUST * way[k].speed * ahead;
    return 0;
}

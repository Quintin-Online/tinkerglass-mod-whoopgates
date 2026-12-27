// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/line.h"

#include <stddef.h>

#include "race/straight.h"

#define LINE_MM 1200            /* from the marker, straight: nearly always the marker is still read there, and its tilt, which is read badly, does not matter */
#define ROUND_MS 100            /* the sights so long before the line and after it say when it was */
#define NEAREST_MS 200          /* without them, the sights in so long at the end nearest to it */
#define FAR_MS 350              /* longer than this from those it is not worked out */

/* The first sight inside the line since the drone came: up to the last one all are. NULL: the last one is not */
static const wg_sight *first_inside(const wg_trail *t) {
    const wg_sight *first = NULL;
    for (int i = 0; ; i++) {
        const wg_sight *s = wg_trail_back(t, i);
        if (!s || wg_sight_away(s) > LINE_MM || (first && first->ms - s->ms > NEAREST_MS)) return first;
        first = s;
    }
}

/* Whether there is a sight outside the line shortly before one. */
static int came_from_outside(const wg_trail *t, const wg_sight *first) {
    for (int i = 0; ; i++) {
        const wg_sight *s = wg_trail_back(t, i);
        if (!s || first->ms - s->ms > ROUND_MS) return 0;
        if (s->ms < first->ms) return 1;
    }
}

/* When the drone was at the line, by the sights from one time to another; from there on. 0, or -1: they do not say. */
static int by_sights(const wg_trail *t, int64_t from, int64_t to, double *ms) {
    const wg_sight *seen[WG_TRAIL];
    double at[WG_TRAIL], mm[WG_TRAIL];
    wg_straight way;
    const int n = wg_trail_between(t, from, to, seen);
    for (int i = 0; i < n; i++) {
        at[i] = (double)(seen[i]->ms - from);
        mm[i] = wg_sight_away(seen[i]);
    }
    if (wg_straight_fit(at, mm, n, &way) < 0 || way.speed >= 0) return -1;
    *ms = (LINE_MM - way.at) / way.speed;
    return *ms < -FAR_MS || *ms > (double)(to - from) + FAR_MS ? -1 : 0;
}

double wg_line_when(const wg_trail *t, int *read) {
    const wg_sight *first = first_inside(t), *nearest = first ? first : wg_trail_back(t, 0);
    const int seen = first && came_from_outside(t, first);
    int64_t from = nearest->ms - NEAREST_MS, to = nearest->ms;          /* lost before the line */
    if (first) { from = first->ms; to = from + NEAREST_MS; }
    if (seen) { from = first->ms - ROUND_MS; to = first->ms + ROUND_MS; }
    double ms;
    const int known = by_sights(t, from, to, &ms) == 0;
    *read = known && seen && ms >= 0 && ms <= (double)(to - from);
    return known ? (double)from + ms : (double)nearest->ms;
}

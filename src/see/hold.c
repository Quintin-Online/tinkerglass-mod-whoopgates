// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/hold.h"

#include <math.h>

#define N WG_HOLD_CELLS
#define ROUND 1.5               /* sides of the marker: its white edge is part of what it looks like */
#define STEPS 16                /* so many to each side, of an eighth of a side: how far it is looked for */
#define FINER 3                 /* then so many times round the best place, each time in steps half as large */
#define SIZES 0.06              /* and so much larger and smaller */
/* How alike it has to be: 1 is the same. In four recordings of the goggles (2026-12-09 and 10) markers were not read for 50 to 700 ms 258 times: 231 were still held
 * when they were read again, one of them more than half a side beside its place. */
#define ALIKE 0.7
#define FLAT 12.0               /* grey levels: a part with less in it looks like nothing */

/* The cells round x, y, as far from their mean as they are, together 1. 0, or -1: beside the part, or flat. */
static int cells(const wg_part *p, double x, double y, double side, float out[N * N]) {
    const double cell = side * ROUND / N, left = x - p->x0 - cell * (N - 1) / 2, top = y - p->y0 - cell * (N - 1) / 2;
    if (left < 0 || top < 0 || left + cell * (N - 1) >= p->w || top + cell * (N - 1) >= p->h) return -1;
    int at[N];
    float mean = 0, all = 0;
    for (int i = 0; i < N; i++) at[i] = (int)(left + i * cell);
    for (int j = 0; j < N; j++) {
        const uint8_t *row = p->px + (int)(top + j * cell) * p->w;
        for (int i = 0; i < N; i++) mean += out[j * N + i] = row[at[i]];
    }
    mean /= N * N;
    for (int i = 0; i < N * N; i++) { out[i] -= mean; all += out[i] * out[i]; }
    if (all < N * N * FLAT * FLAT) return -1;
    const float one = 1 / sqrtf(all);
    for (int i = 0; i < N * N; i++) out[i] *= one;
    return 0;
}

typedef struct { double x, y, side, alike; } place;

static void middle(const double corner[4][2], place *out) {
    *out = (place){ 0 };
    for (int i = 0; i < 4; i++) {
        const double *a = corner[i], *b = corner[(i + 1) % 4];
        out->x += a[0] / 4;
        out->y += a[1] / 4;
        out->side += hypot(a[0] - b[0], a[1] - b[1]) / 4;
    }
}

static void try(const wg_held *h, const wg_part *p, double x, double y, double side, place *best) {
    float now[N * N], alike = 0;
    if (cells(p, x, y, side, now) < 0) return;
    for (int i = 0; i < N * N; i++) alike += now[i] * h->cell[i];
    if (alike > best->alike) *best = (place){ x, y, side, alike };
}

void wg_hold_keep(wg_held *h, const wg_part *p, const double corner[4][2]) {
    place at;
    middle(corner, &at);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) h->corner[i][k] = corner[i][k];
    h->known = cells(p, at.x, at.y, at.side, h->cell) == 0;
}

int wg_hold_find(wg_held *h, const wg_part *p, double x, double y) {
    place was, best = { 0 };
    if (!h->known) return -1;
    middle(h->corner, &was);
    double step = was.side / 8;
    for (int j = -STEPS; j <= STEPS; j++) for (int i = -STEPS; i <= STEPS; i++) try(h, p, x + i * step, y + j * step, was.side, &best);
    double sizes = SIZES;
    for (int n = 0; n < FINER && best.alike > 0; n++, sizes /= 2) {
        const place from = best;
        step /= 2;
        for (int s = -1; s <= 1; s++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++)
            try(h, p, from.x + i * step, from.y + j * step, from.side * (1 + s * sizes), &best);
    }
    if (best.alike < ALIKE) return -1;
    for (int i = 0; i < 4; i++) {
        h->corner[i][0] = best.x + (h->corner[i][0] - was.x) * best.side / was.side;
        h->corner[i][1] = best.y + (h->corner[i][1] - was.y) * best.side / was.side;
    }
    return 0;
}

double wg_hold_off(const wg_held *h, const double corner[4][2]) {
    place was, is;
    middle(h->corner, &was);
    middle(corner, &is);
    return hypot(is.x - was.x, is.y - was.y) / is.side;
}

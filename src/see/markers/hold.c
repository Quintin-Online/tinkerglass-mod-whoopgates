// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/markers/hold.h"

#include <math.h>
#include <stddef.h>

#define N WG_HOLD_CELLS
#define ROUND 1.5               /* sides of the marker: its white edge is part of what it looks like */
#define STEPS 16                /* so many to each side: how far it is looked for */
#define FOURTHS 4               /* THIRDS steps are so many cells: a step is an eighth of a side */
#define THIRDS 3
#define WIDE (2 * STEPS / THIRDS * FOURTHS + N)         /* cells a side of all places THIRDS steps apart */
#define ONE 16384.0f            /* 1 in wg_held.cell */
#define FINER 3                 /* then so many times round the best place, each time in steps half as large */
#define SIZES 0.06              /* and so much larger and smaller */
/* How alike it has to be: 1 is the same. In four recordings of the goggles (2026-12-09 and 10) markers were not read for 50 to 700 ms 258 times: 231 were still held
 * when they were read again, one of them more than half a side beside its place. */
#define ALIKE 0.7
#define FLAT 12.0               /* grey levels: a part with less in it looks like nothing */

/* n x n cells of the part from left, top on, the outermost ones again beside it. */
static void cells(const wg_part *p, double left, double top, double cell, int n, uint8_t *out) {
    int at[WIDE];
    for (int i = 0; i < n; i++) at[i] = (int)fmin(fmax(left + i * cell, 0), p->w - 1);
    for (int j = 0; j < n; j++) {
        const uint8_t *row = p->px + (ptrdiff_t)fmin(fmax(top + j * cell, 0), p->h - 1) * p->w;
        for (int i = 0; i < n; i++) out[j * n + i] = row[at[i]];
    }
}

static int inside(const wg_part *p, double left, double top, double cell) {
    return left >= 0 && top >= 0 && left + cell * (N - 1) < p->w && top + cell * (N - 1) < p->h;
}

/* N x N cells of rows of wide: how far they are from their mean, together. 0: flat */
static float apart(int64_t sum, int64_t squares) {
    const float all = (float)(squares * N * N - sum * sum) / (N * N);
    return all < N * N * FLAT * FLAT ? 0 : sqrtf(all);
}

/* How much N x N cells of rows of wide look like the marker. Whole numbers: the compiler takes many at a time. */
static float alike(const wg_held *h, const uint8_t *px, int wide) {
    int32_t sum = 0, squares = 0, both = 0;
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
        const int32_t v = px[j * wide + i];
        sum += v;
        squares += v * v;
        both += v * h->cell[j * N + i];
    }
    const float all = apart(sum, squares);
    return all > 0 ? (float)both / (all * ONE) : 0;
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

static void better(place *best, double x, double y, double side, float is) {
    if (is > best->alike) *best = (place){ x, y, side, is };
}

static void try(const wg_held *h, const wg_part *p, double x, double y, double side, place *best) {
    const double cell = side * ROUND / N, left = x - p->x0 - cell * (N - 1) / 2, top = y - p->y0 - cell * (N - 1) / 2;
    uint8_t now[N * N];
    if (!inside(p, left, top, cell)) return;
    cells(p, left, top, cell, N, now);
    better(best, x, y, side, alike(h, now, N));
}

/* All places up to STEPS steps from x, y. The cells of a place are those of the one THIRDS steps beside it but for FOURTHS rows or columns: each is read once. */
static void try_all(const wg_held *h, const wg_part *p, double x, double y, double side, place *best) {
    const double cell = side * ROUND / N, step = cell * FOURTHS / THIRDS;
    uint8_t now[WIDE * WIDE];
    for (int b = 0; b < THIRDS; b++) for (int a = 0; a < THIRDS; a++) {
        const double left = x + (a - STEPS) * step - p->x0 - cell * (N - 1) / 2, top = y + (b - STEPS) * step - p->y0 - cell * (N - 1) / 2;
        cells(p, left, top, cell, WIDE, now);
        for (int j = 0; b + j * THIRDS <= 2 * STEPS; j++) for (int i = 0; a + i * THIRDS <= 2 * STEPS; i++) {
            if (!inside(p, left + i * FOURTHS * cell, top + j * FOURTHS * cell, cell)) continue;
            better(best, x + (a + i * THIRDS - STEPS) * step, y + (b + j * THIRDS - STEPS) * step, side, alike(h, now + (ptrdiff_t)(j * WIDE + i) * FOURTHS, WIDE));
        }
    }
}

void wg_hold_keep(wg_held *h, const wg_part *p, const double corner[4][2]) {
    place at;
    middle(corner, &at);
    const double cell = at.side * ROUND / N, left = at.x - p->x0 - cell * (N - 1) / 2, top = at.y - p->y0 - cell * (N - 1) / 2;
    uint8_t now[N * N];
    int64_t sum = 0, squares = 0;
    for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) h->corner[i][k] = corner[i][k];
    cells(p, left, top, cell, N, now);
    for (int i = 0; i < N * N; i++) { sum += now[i]; squares += (int64_t)now[i] * now[i]; }
    const float all = inside(p, left, top, cell) ? apart(sum, squares) : 0;
    h->known = all > 0;
    for (int i = 0; h->known && i < N * N; i++) h->cell[i] = (int16_t)lrintf(((float)now[i] - (float)sum / (N * N)) / all * ONE);
}

int wg_hold_find(wg_held *h, const wg_part *p, double x, double y) {
    place was, best = { 0 };
    if (!h->known) return -1;
    middle(h->corner, &was);
    try_all(h, p, x, y, was.side, &best);
    double step = was.side * ROUND / N * FOURTHS / THIRDS, sizes = SIZES;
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

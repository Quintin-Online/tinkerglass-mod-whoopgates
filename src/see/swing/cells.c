// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/swing/cells.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "lens/equations.h"

#define LOOKED 1.65             /* radians from the middle: further out no cell is looked at, so that one can be turned further out */
#define ANGLES 400              /* so many up to WG_CELLS_WIDEST, for the polynomial */
#define A_LITTLE 0.01           /* radians: a turn over which a cell's place moves evenly */
#define NO_RAY (-2)             /* a ray's z, which is never below -1 */
#define N WG_CELLS_BEND

/* How far from the middle an angle is seen, over its sine, by least squares over its cosine: no roots and arcs for every cell. */
static void bend_of(const wg_lens *l, float bend[N]) {
    double a[N * N] = { 0 }, b[N] = { 0 };
    for (int k = 1; k <= ANGLES; k++) {
        const double at = WG_CELLS_WIDEST * k / ANGLES;
        double p[N] = { 1 };
        for (int i = 1; i < N; i++) p[i] = p[i - 1] * cos(at);
        for (int i = 0; i < N; i++) {
            b[i] += p[i] * wg_lens_bend(l, at) / sin(at);
            for (int j = 0; j < N; j++) a[i * N + j] += p[i] * p[j];
        }
    }
    if (wg_equations_split(a, N) == 0) wg_equations_solve(a, N, b);         /* always: the angles are the same for every lens */
    for (int i = 0; i < N; i++) bend[i] = (float)b[i];
}

/* How a cell's place moves when the camera turns a little round each axis. */
static void way_of(const wg_cells *c, const double p[3], float way[3][2]) {
    float a[2], b[2];
    wg_cells_place(c, (float)p[0], (float)p[1], (float)p[2], &a[0], &a[1]);
    for (int k = 0; k < 3; k++) {
        const double t[3] = { k == 0 ? A_LITTLE : 0, k == 1 ? A_LITTLE : 0, k == 2 ? A_LITTLE : 0 };
        wg_cells_place(c, (float)(p[0] + t[1] * p[2] - t[2] * p[1]), (float)(p[1] + t[2] * p[0] - t[0] * p[2]), (float)(p[2] + t[0] * p[1] - t[1] * p[0]), &b[0], &b[1]);
        for (int r = 0; r < 2; r++) way[k][r] = (float)((b[r] - a[r]) / A_LITTLE);
    }
}

void wg_cells_begin(wg_cells *c, const wg_lens *lens, int w, int h, double pixels) {
    memset(c, 0, sizeof *c);
    c->w = w;
    c->h = h;
    c->x[0] = (float)(lens->cx / pixels - 0.5);
    c->x[1] = (float)(lens->fx / pixels);
    c->y[0] = (float)(lens->cy / pixels - 0.5);
    c->y[1] = (float)(lens->fy / pixels);
    bend_of(lens, c->bend);
    for (int i = 0; i < w * h; i++) {
        const int column = i % w, row = i / w;
        double p[3];
        c->ray[i][2] = NO_RAY;
        if (wg_lens_ray(lens, (double[2]){ (column + 0.5) * pixels, (row + 0.5) * pixels }, p) < 0 || p[2] < cos(LOOKED)) continue;
        for (int k = 0; k < 3; k++) c->ray[i][k] = (float)p[k];
        way_of(c, p, c->way[i]);
    }
}

void wg_cells_coarser(const float *from, int from_w, float *to, int w, int h) {
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        const float *p = from + (ptrdiff_t)WG_CELL * (y * from_w + x);
        float sum = 0;
        for (int i = 0; i < WG_CELL * WG_CELL; i++) sum += p[i / WG_CELL * from_w + i % WG_CELL];
        to[y * w + x] = sum / (WG_CELL * WG_CELL);
    }
}

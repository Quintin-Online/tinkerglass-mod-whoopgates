// SPDX-License-Identifier: AGPL-3.0-or-later
/* Gauss and Newton on the brightness of the cells (B. Lucas, T. Kanade, "An iterative image registration technique", IJCAI 1981; the slopes taken from the
 * picture before as in S. Baker, I. Matthews, "Lucas-Kanade 20 years on", IJCV 56(3), 2004), for three angles alone. */
#include "see/swing/align.h"

#include <math.h>
#include <stddef.h>

#include "lens/equations.h"
#include "see/markers/pose.h"

#define ROBUST 0.5              /* a cell this share of the picture's contrast off counts a quarter: something near, a gate, a person */
#define ROUNDS 4                /* steps at most */
#define DONE 3e-5               /* radians: a step that small is the last */
#define LEAST_COUNT 5           /* with fewer cells that count, */
#define LEAST_SHARE 5           /* or fewer than one in five of all in both pictures, no answer */
#define FLAT 1.0                /* grey levels squared: a picture with less in it is taken for one with so much */
#define GAIN_LEAST 0.6f         /* the light does not change more from one picture to the next */
#define GAIN_MOST 1.6f
#define INSIDE 1.001f           /* cells: so far from the last column and row there is another cell to each side */

/* The cells that are in both pictures; there: what the picture now has where each is. scale: from a difference to how much a cell counts */
typedef struct { int n; short id[WG_CELLS]; float there[WG_CELLS], slope[WG_CELLS][3], scale; } both;
/* How the brightness changed as a whole: now = gain x old + lift */
typedef struct { float gain, lift; } light;
/* Sums over them: of the slopes with each other and with the difference; how much is left of that, how much does not fit, and of how much */
typedef struct { float slopes[3][3], by[3], left, off, most; } sums;

/* The slopes of the picture before for the three angles, and how much is in it: its standard deviation. */
static double slopes(const wg_pair *p, float slope[WG_CELLS][3]) {
    const wg_cells *c = p->cells;
    double sum = 0, squares = 0;
    int n = 0;
    for (int y = 1; y < c->h - 1; y++) for (int x = 1; x < c->w - 1; x++) {
        const int i = y * c->w + x;
        const float *o = p->old + i;
        if (!wg_cells_seen(c, i)) continue;
        const float across = (o[1] - o[-1]) / 2, down = (o[c->w] - o[-c->w]) / 2;
        for (int k = 0; k < 3; k++) slope[i][k] = across * c->way[i][k][0] + down * c->way[i][k][1];
        sum += *o;
        squares += *o * *o;
        n++;
    }
    return sqrt(fmax(squares / n - sum / n * sum / n, FLAT));
}

/* Turns every cell of the picture before and takes what the one now has there. */
static void warp(const wg_pair *pair, const double turn[3], both *out) {
    const wg_cells *c = pair->cells;
    const float behind = cosf((float)WG_CELLS_WIDEST);
    float r[3][3];
    out->n = 0;
    for (int k = 0; k < 3; k++) {
        double axis[3];
        wg_turn(turn, (double[3]){ k == 0, k == 1, k == 2 }, axis);
        for (int i = 0; i < 3; i++) r[i][k] = (float)axis[i];
    }
    for (int y = 1; y < c->h - 1; y++) for (int x = 1; x < c->w - 1; x++) {
        const float *p = c->ray[y * c->w + x], z = r[2][0] * p[0] + r[2][1] * p[1] + r[2][2] * p[2];
        float u, v;
        if (!wg_cells_seen(c, y * c->w + x) || z < behind) continue;
        wg_cells_place(c, r[0][0] * p[0] + r[0][1] * p[1] + r[0][2] * p[2], r[1][0] * p[0] + r[1][1] * p[1] + r[1][2] * p[2], z, &u, &v);
        if (!(u >= 0 && v >= 0 && u < (float)c->w - INSIDE && v < (float)c->h - INSIDE)) continue;
        const float *q = pair->now + (ptrdiff_t)v * c->w + (int)u, *below = q + c->w, a = u - (float)(int)u, b = v - (float)(int)v;
        out->id[out->n] = (short)(y * c->w + x);
        out->there[out->n++] = (1 - b) * (q[0] + a * (q[1] - q[0])) + b * (below[0] + a * (below[1] - below[0]));
    }
}

static inline float weight(float off, float scale, float counts) { const float one = 1 / (1 + off * off * scale); return one * one * counts; }

/* How the light changed, by the cells that fitted before. 0, or -1: too few. */
static int relight(const wg_pair *p, const both *b, light *l) {
    float sum = 0, old = 0, new = 0, squares = 0, mixed = 0;
    for (int k = 0; k < b->n; k++) {
        const float o = p->old[b->id[k]], t = weight(b->there[k] - l->gain * o - l->lift, b->scale, p->counts[b->id[k]]);
        sum += t;
        old += t * o;
        new += t * b->there[k];
        squares += t * o * o;
        mixed += t * o * b->there[k];
    }
    if (b->n < p->cells->w * p->cells->h / LEAST_SHARE || sum < LEAST_COUNT) return -1;
    l->gain = fminf(fmaxf((mixed - old * new / sum) / fmaxf(squares - old * old / sum, 1), GAIN_LEAST), GAIN_MOST);
    l->lift = (new - l->gain * old) / sum;
    return 0;
}

static void add_up(const wg_pair *p, const both *b, const light *l, sums *s) {
    *s = (sums){ .left = 0 };
    for (int k = 0; k < b->n; k++) {
        const int i = b->id[k];
        const float d = b->there[k] - l->gain * p->old[i] - l->lift, t = weight(d, b->scale, p->counts[i]), *e = b->slope[i], far = d * d * b->scale;
        s->off += p->counts[i] * far / (1 + far);
        s->most += p->counts[i];
        s->left += t * d * d;
        for (int j = 0; j < 3; j++) {
            s->by[j] += t * e[j] * d;
            for (int q = 0; q < 3; q++) s->slopes[j][q] += t * e[j] * e[q];
        }
    }
}

/* The step that takes most of the difference away, and how well it fits so far. 0, or -1: it does not tell. */
static int step_of(const sums *s, int n, float gain, double step[3], wg_match *out) {
    double l[9], room[3], unsure = 0;
    for (int i = 0; i < 9; i++) l[i] = s->slopes[i / 3][i % 3];
    if (wg_equations_split(l, 3) < 0) return -1;
    for (int i = 0; i < 3; i++) {
        unsure += wg_equations_unsure(l, 3, i, room);
        step[i] = -s->by[i] / gain;
    }
    wg_equations_solve(l, 3, step);
    *out = (wg_match){ s->off / s->most, sqrt(unsure * s->left / n) / gain };
    return 0;
}

/* One look at how the picture turned so far fits, and the next step. 0, or -1. */
static int look(const wg_pair *p, const double turn[3], both *b, light *l, double step[3], wg_match *out) {
    sums s;
    warp(p, turn, b);
    if (relight(p, b, l) < 0) return -1;
    add_up(p, b, l, &s);
    return step_of(&s, b->n, l->gain, step, out);
}

int wg_align(const wg_pair *p, double turn[3], wg_match *out) {
    both b;
    light l = { 1, 0 };
    const double contrast = slopes(p, b.slope);
    b.scale = (float)(1 / (ROBUST * contrast * ROBUST * contrast));
    for (int round = 0;; round++) {
        double step[3];
        if (look(p, turn, &b, &l, step, out) < 0) return -1;
        if (round == ROUNDS || wg_turn_size(step) < DONE) return 0;
        /* the slopes are the old picture's: it is turned before what was known, not after */
        wg_turn_after(turn, step, turn);
    }
}

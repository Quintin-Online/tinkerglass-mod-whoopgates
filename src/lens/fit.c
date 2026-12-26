// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/fit.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define ROUNDS 25
#define TINY 1e-12              /* a pivot this small beside its number's own size: not told by the errors */

/* a = its lower triangle times that turned over, in place; -1: not possible */
static int split(double *a, int n) {
    for (int i = 0; i < n; i++) {
        double own = a[i * n + i];
        for (int j = 0; j <= i; j++) {
            double s = a[i * n + j];
            for (int k = 0; k < j; k++) s -= a[i * n + k] * a[j * n + k];
            if (i != j) a[i * n + j] = s / a[j * n + j];
            else if (s > own * TINY && s > 0) a[i * n + i] = sqrt(s);
            else return -1;
        }
    }
    return 0;
}

static void solve(const double *l, int n, double *b) {
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < i; k++) b[i] -= l[i * n + k] * b[k];
        b[i] /= l[i * n + i];
    }
    for (int i = n; i-- > 0;) {
        for (int k = i + 1; k < n; k++) b[i] -= l[k * n + i] * b[k];
        b[i] /= l[i * n + i];
    }
}

static double squares(const double *e, int m) {
    double s = 0;
    for (int i = 0; i < m; i++) s += e[i] * e[i];
    return s;
}

/* What is worked with: n numbers, m errors. j: the errors' slopes; jj = J'J, je = J'e; e: the errors now. next: the numbers a step further, e2: their errors. */
typedef struct { int n, m; wg_errors *f; const void *about; double *j, *jj, *l, *je, *step, *next, *e, *e2; } work;

/* Room for all of it, to be freed, or NULL. */
static double *room_for(work *w) {
    const size_t N = (size_t)w->n, M = (size_t)w->m;
    double *room = malloc(sizeof *room * (N * M + 2 * N * N + 3 * N + 2 * M));
    if (!room) return NULL;
    w->j = room;
    w->jj = w->j + N * M;
    w->l = w->jj + N * N;
    w->je = w->l + N * N;
    w->step = w->je + N;
    w->next = w->step + N;
    w->e = w->next + N;
    w->e2 = w->e + M;
    return room;
}

/* The slopes of the errors, by small steps, as the products the solution needs. */
static void slopes(const work *w, double *p) {
    const int n = w->n, m = w->m;
    double *j = w->j;
    for (int i = 0; i < n; i++) {
        double was = p[i], step = 1e-6 * (fabs(was) + 1e-2);
        p[i] = was + step;
        w->f(p, j + i * m, w->about);
        p[i] = was;
        for (int k = 0; k < m; k++) j[i * m + k] = (j[i * m + k] - w->e[k]) / step;
    }
    for (int a = 0; a < n; a++) {
        for (int b = 0; b <= a; b++) {
            double s = 0;
            for (int k = 0; k < m; k++) s += j[a * m + k] * j[b * m + k];
            w->jj[a * n + b] = w->jj[b * n + a] = s;
        }
        w->je[a] = 0;
        for (int k = 0; k < m; k++) w->je[a] += j[a * m + k] * w->e[k];
    }
}

/* The numbers a step further, and their errors; the more damp, the shorter the step. 0, or -1: there is none. */
static int try_step(const work *w, const double *p, double damp) {
    const int n = w->n;
    memcpy(w->l, w->jj, sizeof *w->l * (size_t)n * (size_t)n);
    for (int i = 0; i < n; i++) w->l[i * n + i] *= 1 + damp;
    if (split(w->l, n) < 0) return -1;
    for (int i = 0; i < n; i++) w->step[i] = -w->je[i];
    solve(w->l, n, w->step);
    for (int i = 0; i < n; i++) w->next[i] = p[i] + w->step[i];
    w->f(w->next, w->e2, w->about);
    return 0;
}

/* Takes the longest step that makes the errors no larger; best: their squares. 1 when there is none, or hardly anything left to gain. */
static int go_on(const work *w, double *p, double *best, double *damp) {
    for (; *damp <= 1e12; *damp *= 10) {
        if (try_step(w, p, *damp) < 0) continue;
        const double now = squares(w->e2, w->m);
        if (!(now <= *best)) continue;
        const int done = *best - now <= 1e-7 * *best + DBL_MIN;
        memcpy(p, w->next, sizeof *p * (size_t)w->n);
        memcpy(w->e, w->e2, sizeof *w->e * (size_t)w->m);
        *best = now;
        if (*damp > 1e-9) *damp /= 10;
        return done;
    }
    return 1;
}

/* How far each number can be off. 0, or -1: the errors do not tell. */
static int spreads(const work *w, double *p, double best, double *out) {
    const int n = w->n, m = w->m;
    slopes(w, p);
    if (split(w->jj, n) < 0) return -1;
    for (int i = 0; i < n; i++) {
        memset(w->step, 0, sizeof *w->step * (size_t)n);
        w->step[i] = 1;
        solve(w->jj, n, w->step);
        out[i] = sqrt(w->step[i] * best / (m > n ? m - n : 1));
    }
    return 0;
}

double wg_fit(double *p, int n, int m, wg_errors *f, const void *about, double *spread) {
    work w = { .n = n, .m = m, .f = f, .about = about };
    double *room = room_for(&w), damp = 1e-3;
    if (!room) return -1;
    f(p, w.e, about);
    double best = squares(w.e, m);
    for (int round = 0, done = 0; round < ROUNDS && !done && isfinite(best); round++) {
        slopes(&w, p);
        done = go_on(&w, p, &best, &damp);
    }
    const int told = isfinite(best) && (!spread || spreads(&w, p, best, spread) == 0);
    free(room);
    return told ? sqrt(best / m) : -1;
}

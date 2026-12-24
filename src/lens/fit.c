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

/* The slopes of the errors, by small steps, as the products the solution needs: jj = J'J, je = J'e. */
static void slopes(double *p, int n, int m, wg_errors *f, const void *about, const double *e, double *j, double *jj, double *je) {
    for (int i = 0; i < n; i++) {
        double was = p[i], step = 1e-6 * (fabs(was) + 1e-2);
        p[i] = was + step;
        f(p, j + i * m, about);
        p[i] = was;
        for (int k = 0; k < m; k++) j[i * m + k] = (j[i * m + k] - e[k]) / step;
    }
    for (int a = 0; a < n; a++) {
        for (int b = 0; b <= a; b++) {
            double s = 0;
            for (int k = 0; k < m; k++) s += j[a * m + k] * j[b * m + k];
            jj[a * n + b] = jj[b * n + a] = s;
        }
        je[a] = 0;
        for (int k = 0; k < m; k++) je[a] += j[a * m + k] * e[k];
    }
}

double wg_fit(double *p, int n, int m, wg_errors *f, const void *about, double *spread) {
    size_t N = (size_t)n, M = (size_t)m;
    double *room = malloc(sizeof *room * (N * M + 2 * N * N + 3 * N + 2 * M));
    if (!room) return -1;
    double *j = room, *jj = j + N * M, *l = jj + N * N, *je = l + N * N, *step = je + N, *next = step + N, *e = next + N, *e2 = e + M;
    double result = -1, damp = 1e-3, best;
    f(p, e, about);
    best = squares(e, m);
    for (int round = 0, done = 0; round < ROUNDS && !done && isfinite(best); round++) {
        slopes(p, n, m, f, about, e, j, jj, je);
        for (;; damp *= 10) {
            if (damp > 1e12) { done = 1; break; }
            memcpy(l, jj, sizeof *l * N * N);
            for (int i = 0; i < n; i++) l[i * n + i] *= 1 + damp;
            if (split(l, n) < 0) continue;
            for (int i = 0; i < n; i++) step[i] = -je[i];
            solve(l, n, step);
            for (int i = 0; i < n; i++) next[i] = p[i] + step[i];
            f(next, e2, about);
            double now = squares(e2, m);
            if (!(now <= best)) continue;
            done = best - now <= 1e-7 * best + DBL_MIN;
            memcpy(p, next, sizeof *p * N);
            memcpy(e, e2, sizeof *e * M);
            best = now;
            damp = damp > 1e-9 ? damp / 10 : damp;
            break;
        }
    }
    if (isfinite(best)) result = sqrt(best / m);
    if (result >= 0 && spread) {
        slopes(p, n, m, f, about, e, j, jj, je);
        if (split(jj, n) < 0) result = -1;
        for (int i = 0; result >= 0 && i < n; i++) {
            memset(step, 0, sizeof *step * N);
            step[i] = 1;
            solve(jj, n, step);
            spread[i] = sqrt(step[i] * best / (m > n ? m - n : 1));
        }
    }
    free(room);
    return result;
}

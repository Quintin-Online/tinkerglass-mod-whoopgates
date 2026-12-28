// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/equations.h"

#include <math.h>

#define TINY 1e-12              /* a pivot this small beside its number's own size: not told */

int wg_equations_split(double *a, int n) {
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

void wg_equations_solve(const double *l, int n, double *b) {
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < i; k++) b[i] -= l[i * n + k] * b[k];
        b[i] /= l[i * n + i];
    }
    for (int i = n; i-- > 0;) {
        for (int k = i + 1; k < n; k++) b[i] -= l[k * n + i] * b[k];
        b[i] /= l[i * n + i];
    }
}

double wg_equations_unsure(const double *l, int n, int i, double *room) {
    for (int k = 0; k < n; k++) room[k] = k == i;
    wg_equations_solve(l, n, room);
    return room[i];
}

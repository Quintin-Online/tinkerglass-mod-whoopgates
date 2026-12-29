/*
 * equations.h — equations whose numbers mirror each other over the diagonal, as those of least squares do (Cholesky).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_EQUATIONS_H
#define WHOOPGATES_EQUATIONS_H

/* a: n rows of n numbers. In place it becomes a lower triangle, which times itself turned over is a. 0, or -1: they do not tell. */
int wg_equations_split(double *a, int n);

/* l: what that made; b: the right sides in, the answers out. */
void wg_equations_solve(const double *l, int n, double *b);

/* The number at i, i of what a times is 1: how unsure the i-th answer is. room: for n numbers */
double wg_equations_unsure(const double *l, int n, int i, double *room);

#endif

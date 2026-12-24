/*
 * fit.h — least squares: the numbers p for which f's m errors are smallest together (Levenberg-Marquardt).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FIT_H
#define WHOOPGATES_FIT_H

typedef void wg_errors(const double *p, double *errors, const void *about);

/* p: n numbers, a first guess in, the best ones out. spread: how far each of them can be off (one standard
 * deviation), or NULL. The errors' root mean square, or -1: no memory, or the errors do not tell a spread asked for. */
double wg_fit(double *p, int n, int m, wg_errors *f, const void *about, double *spread);

#endif

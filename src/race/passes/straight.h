/*
 * straight.h — the straight line along which a number changes, when some of its readings are wrong.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_STRAIGHT_H
#define WHOOPGATES_STRAIGHT_H

#include "race/passes/trail.h"

typedef struct { double at, speed; } wg_straight;       /* at ms 0, and a ms */

/* Through at most WG_TRAIL readings, with the least sum of distances: a line of least squares would follow the wrong ones. 0, or -1: too few, or all of one time. */
int wg_straight_fit(const double *ms, const double *v, int n, wg_straight *out);

#endif

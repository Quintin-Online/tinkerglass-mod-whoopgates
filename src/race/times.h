/*
 * times.h — the times of the laps flown so far: the last one, the best, and the best three in a row.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TIMES_H
#define WHOOPGATES_TIMES_H

/* read: it is exact, both its ends were read at the clock's line (line.h); ms 0: none yet */
typedef struct { double ms; int read; } wg_time;

/* laps: how many; row: of these, how many without a break up to now; before: the last two. All zero: none */
typedef struct { int laps, row; wg_time last, best, best3, before[2]; } wg_times;

/* sure: the drone did fly through the first gate both times. A lap that is not counts, but it is no best one, nor in a row with others. */
void wg_times_add(wg_times *t, wg_time lap, int sure);

/* A lap that does not count: the next one is not in a row with those before. */
void wg_times_break(wg_times *t);

#endif

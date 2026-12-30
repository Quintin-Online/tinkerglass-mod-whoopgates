/*
 * timed.h — one game against the clock: 3, 2, 1, GO, and then so long.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TIMED_H
#define WHOOPGATES_TIMED_H

#include <stdint.h>

/* go: when its clock begins to run, 0: it has not begun; length: how long it takes; ms */
typedef struct { int64_t go, length; } wg_timed;

/* From ms on it is counted down to. */
void wg_timed_begin(wg_timed *t, int64_t ms);

/* What is called out: 3, 2, 1, WG_TIMED_GO for a second, or nothing. */
enum { WG_TIMED_SILENT, WG_TIMED_GO = 4 };
int wg_timed_calls(const wg_timed *t, int64_t ms);

/* The time was up just now: for as long as each of those is called out. */
int wg_timed_over(const wg_timed *t, int64_t ms);

/* How much time is left, ms: all of it before it goes. */
double wg_timed_left(const wg_timed *t, int64_t ms);

/* Whether something done at ms was done in the game. */
int wg_timed_has(const wg_timed *t, double ms);

#endif

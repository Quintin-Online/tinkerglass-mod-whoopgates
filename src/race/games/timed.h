/*
 * timed.h — one game against the clock: 3, 2, 1, GO, and then so long.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TIMED_H
#define WHOOPGATES_TIMED_H

#include <stdint.h>

#define WG_TIMED_MS 60000

/* go: when its clock begins to run, ms. All zero: there is none */
typedef struct { int64_t go; } wg_timed;

/* ready: it can be played now. Then it is counted down to it, once; when it cannot any more that game is over, and the next one begins anew. */
void wg_timed_wait(wg_timed *t, int ready, int64_t ms);

/* What is called out: 3, 2, 1, WG_TIMED_GO for a second, or nothing. */
enum { WG_TIMED_SILENT, WG_TIMED_GO = 4 };
int wg_timed_calls(const wg_timed *t, int64_t ms);

/* How much time is left, ms: all of it before it goes. */
double wg_timed_left(const wg_timed *t, int64_t ms);

/* Whether something done at ms was done in the game. */
int wg_timed_has(const wg_timed *t, double ms);

#endif

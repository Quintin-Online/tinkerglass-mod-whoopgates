/*
 * race.h — a race as it goes: the track is learned, or flown for laps, and what happened last.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RACE_H
#define WHOOPGATES_RACE_H

#include "race/laps.h"
#include "race/route.h"

/* route: the track, n is 0 without one; learning: another is being learned, so far; said: the last thing that came of a pass (WG_LAP_*), at said_ms; done_ms: when a lap was done last. All zero: no track */
typedef struct { int learning, said; int64_t said_ms, done_ms; wg_route route, so_far; wg_laps laps; } wg_race;

/* The track is learned anew from here on. */
void wg_race_learn(wg_race *r);

/* Learning ends without a track; the one there was stays. */
void wg_race_give_up(wg_race *r);

/* A pass known at ms. 1: with it the track is learned: it is to be saved. */
int wg_race_pass(wg_race *r, const wg_pass *p, int64_t ms);

#endif

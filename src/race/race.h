/*
 * race.h — a race as it goes: the track is learned, or flown for laps, and what happened last.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RACE_H
#define WHOOPGATES_RACE_H

#include "race/laps/heat.h"
#include "race/laps/laps.h"
#include "race/track/route.h"

/* route: the track, n is 0 without one; learning: another is being learned, so far; said: the last thing that came of a pass (WG_LAP_*), at said_ms; done_ms: when a lap was done last; gate_ms: when a pass of one of its gates was known last; results: of the races with this track and number of laps. All zero: no track */
typedef struct { int learning, said; int64_t said_ms, done_ms, gate_ms; wg_route route, so_far; wg_laps laps; wg_heat heat; wg_results results; } wg_race;

/* The track is learned anew from here on. */
void wg_race_learn(wg_race *r);

/* Learning ends without a track; the one there was stays. */
void wg_race_give_up(wg_race *r);

/* What stands above the gates of a track. numbers: so many of them, from the first on, have their place there; next: that of the one to be flown, -1: none is; finish: the first gate is the finish now, and has the flags */
typedef struct { const wg_route *track; int numbers, next, finish; } wg_signs;

/* The last race's finish is what there is to tell: no other one is flown. */
int wg_race_finished(const wg_race *r);

/* The first gate is next, and with it the race ends. */
int wg_race_at_finish(const wg_race *r);

/* From now on a race has so many laps, 0: no end. When that is another number, the one being flown is over. */
void wg_race_of(wg_race *r, int laps);

/* The time goes on: a race without a gate for too long is over. */
void wg_race_wait(wg_race *r, int64_t ms);

/* A pass known at ms. 1: with it the track is learned: it is to be saved. */
int wg_race_pass(wg_race *r, const wg_pass *p, int64_t ms);

#endif

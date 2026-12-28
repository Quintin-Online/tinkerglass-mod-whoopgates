/*
 * heat.h — one race of so many laps: how many are done, and what comes of it once it is flown to the end. MultiGP 2026, 7.6: it ends at the start gate, with the last lap.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_HEAT_H
#define WHOOPGATES_HEAT_H

#include "race/laps/laps.h"
#include "race/laps/results.h"

/* goal: of how many laps it is, 0: it has no end; laps: done so far; ended: the last one was flown to the end, and no other one has had a lap since; began: ms; best: its best lap so far, as in times.h */
typedef struct { int goal, laps, ended; double began, best; } wg_heat;

/* The lap being flown is the last one. */
int wg_heat_last(const wg_heat *h);

/* What came of a pass (WG_LAP_*). 1: with it the race is flown to the end: out is its result */
int wg_heat_take(wg_heat *h, const wg_laps *l, int said, wg_result *out);

#endif

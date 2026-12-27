/*
 * laps.h — a race over a track: which gate is next, and what comes of a missed one. MultiGP 2026, 7.1: it is to be flown before the race goes on.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LAPS_H
#define WHOOPGATES_LAPS_H

#include "race/pass.h"
#include "race/route.h"
#include "race/times.h"

/* running: the clock runs, since started; next: the place of the gate that is to be flown; doubt: it may have been, at maybe: that is not known. All zero: not begun */
typedef struct { int running, next, doubt; wg_pass started, maybe; wg_times times; } wg_laps;

/* STARTED: at the first gate; GATE: the next one was flown; DONE: with it a lap; MISSED: the next one was not; AGAIN: at the first gate too early: that lap does not count, a new one begins */
enum { WG_LAP_NOTHING, WG_LAP_STARTED, WG_LAP_GATE, WG_LAP_DONE, WG_LAP_MISSED, WG_LAP_AGAIN };

/* A pass is known. One of a gate that the track does not have says nothing. */
int wg_laps_pass(wg_laps *l, const wg_route *r, const wg_pass *p);

/* The drone has landed: the lap so far does not count. */
void wg_laps_stop(wg_laps *l);

#endif

/*
 * play.h — what is flown in a game against the clock: the gates, and whether they are more than ever.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PLAY_H
#define WHOOPGATES_PLAY_H

#include "race/games/chase.h"
#include "race/games/timed.h"
#include "race/laps/results.h"
#include "race/passes/pass.h"
#include "race/track/route.h"

/* chase: which gates count; gates: flown through so far, last: the pass of the last one; beaten: that is a new record, since beaten_ms; done: the next one can begin; results: of the games before, played to the end. All zero: nothing is played */
typedef struct { wg_timed timed; wg_chase chase; int gates, beaten, done; int64_t beaten_ms; wg_pass last; wg_results results; } wg_play;

/* The time goes on. ready: a game can be played: then one begins, once. When none can any more it is given up; one whose time is up stays until the next one begins, when it could not be played for a while or the first gate is flown through (wg_play_again). chased: of so many gates one after another is to be flown, 0: any counts; length: how long a game takes, ms; record: the most gates so far. 1: it is beaten, and record is the new one: it is to be saved */
int wg_play_wait(wg_play *p, int ready, int chased, int64_t length, int64_t ms, int *record);

/* It ends at ms, whatever may still be told. As wg_play_wait. */
int wg_play_end(wg_play *p, int64_t ms, int *record);

/* The place of the gate that is to be flown at ms. -1: any, or none any more */
int wg_play_next(const wg_play *p, int64_t ms);

/* Whether a flight through the first gate at ms begins the next game: from 3 s after the time is up. */
int wg_play_again(const wg_play *p, int64_t ms);

/* That has just become so: the pilot is told, for as long as that the time is up. */
int wg_play_asks(const wg_play *p, int64_t ms);

/* A pass is known: maybe only after the time is up. */
void wg_play_pass(wg_play *p, const wg_route *track, const wg_pass *pass);

#endif

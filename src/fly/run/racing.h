/*
 * racing.h — the race while the gates are shown: from the switches and the markers' passes to what is to be drawn of it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RACING_H
#define WHOOPGATES_RACING_H

#include "race/board.h"
#include "race/desk.h"
#include "race/passes/pass.h"
#include "race/race.h"

/* now: the switches; debug: the setting Debug log */
typedef struct { wg_race race; wg_passes passes; wg_desk *desk; wg_switches now; int debug; } wg_racing;

/* As wg_desk_open. 0, or -1 */
int wg_racing_open(wg_racing *r, const char *folder, int debug);

/* The flight begins anew. */
void wg_racing_begin(wg_racing *r);

/* The picture taken at ms was followed. */
void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms);

/* There is no picture to follow: learning begins anew. A lap goes on: the picture may be back soon. */
void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms);

/* A game or Gate numbers is on, there is no track, and none is being learned. */
int wg_racing_needs_track(const wg_racing *r);

/* How many gates the track has. 0: there is none */
int wg_racing_gates(const wg_racing *r);

/* What is to stand above the gates. 0: nothing is */
int wg_racing_signs(const wg_racing *r, wg_signs *out);

/* What is to be told at ms. 0: nothing is */
int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out);

void wg_racing_close(wg_racing *r);

#endif

/*
 * racing.h — the race while the gates are shown: from the switches and the markers' passes to what is to be drawn of it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RACING_H
#define WHOOPGATES_RACING_H

#include "race/board.h"
#include "race/desk.h"
#include "race/games/play.h"
#include "race/passes/pass.h"
#include "race/race.h"
#include "race/track/message.h"

/* message: what is told of learning; play: the game against the clock, if that was chosen; now: the switches; debug: the setting Debug log */
typedef struct { wg_race race; wg_message message; wg_play play; wg_records records; wg_passes passes; wg_desk *desk; wg_switches now; int debug; } wg_racing;

/* As wg_desk_open. 0, or -1 */
int wg_racing_open(wg_racing *r, const char *folder, int debug);

/* The flight begins anew. */
void wg_racing_begin(wg_racing *r);

/* The picture taken at ms was followed. */
void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms);

/* There is no picture to follow: learning begins anew. A lap goes on: the picture may be back soon. */
void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms);

/* Gate numbers is on, there is no track, and none is being learned. */
int wg_racing_needs_track(const wg_racing *r);

/* How many gates the track has. 0: there is none */
int wg_racing_gates(const wg_racing *r);

/* What is to stand above the gates at ms. 0: nothing is */
int wg_racing_signs(const wg_racing *r, int64_t ms, wg_signs *out);

/* What is to be told at ms. 0: nothing is */
int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out);

/* What is told over the picture at ms: of learning a track, that a game is over, or how to play again. 0: nothing is */
int wg_racing_heading(const wg_racing *r, int64_t ms, wg_told *out);

/* A track is being learned: Learn track is on, or a game is chosen and there is none. */
int wg_racing_learning(const wg_racing *r);

/* Where the tinkerglass menu is; NULL: it is not open. */
const wg_box *wg_racing_menu(const wg_racing *r);

/* What is called out at ms: as wg_timed_calls. */
int wg_racing_calls(const wg_racing *r, int64_t ms);

/* The end, at ms. */
void wg_racing_close(wg_racing *r, int64_t ms);

#endif

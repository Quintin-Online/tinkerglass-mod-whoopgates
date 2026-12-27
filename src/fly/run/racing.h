/*
 * racing.h — the race while the gates are shown: from the switches and the markers' passes to what is to be drawn of it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RACING_H
#define WHOOPGATES_RACING_H

#include "race/board.h"
#include "race/desk.h"
#include "race/pass.h"
#include "race/race.h"

/* now: the switches; debug: the setting Debug log */
typedef struct { wg_race race; wg_passes passes; wg_desk *desk; wg_switches now; int debug; } wg_racing;

/* As wg_desk_open. 0, or -1 */
int wg_racing_open(wg_racing *r, const char *folder, int debug, void (*learn_first)(void));

/* The flight begins anew. */
void wg_racing_begin(wg_racing *r);

/* The picture taken at ms was followed. */
void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms);

/* There is no picture to follow: learning begins anew. A lap goes on: the picture may be back soon. */
void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms);

/* The track whose numbers are to be shown, and the place of the next gate. NULL: none are. */
const wg_route *wg_racing_numbers(const wg_racing *r, int *next);

/* What is to be told at ms. 0: nothing is */
int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out);

void wg_racing_close(wg_racing *r);

#endif

/*
 * board.h — what is told of a race while it is flown: words and times.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_BOARD_H
#define WHOOPGATES_BOARD_H

#include "race/race.h"
#include "race/told.h"

/* Learning, that there is no track, and the end of a race are told in the place of the lap; TIME is the whole race's then. */
enum { WG_LAP, WG_TIME, WG_NEXT, WG_LAST, WG_BEST, WG_BEST3, WG_ITEMS };

#define WG_RACED 3              /* races told below each other */
typedef struct { wg_told race, total, best; int rows; } wg_raced;

/* raced: the last races or games flown to the end, the first of them first, rows: how many lines are below its number; one whose finish is still told is not among them. news: something to be glad of, for a while; then: the gate after the next one */
typedef struct { wg_told item[WG_ITEMS]; wg_raced raced[WG_RACED]; wg_told news, then; } wg_board;

/* As it stands at ms. */
void wg_board_make(const wg_race *r, int64_t ms, wg_board *out);

#endif

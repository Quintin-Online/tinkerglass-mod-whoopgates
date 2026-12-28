/*
 * board.h — what is told of a race while it is flown: words and times.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_BOARD_H
#define WHOOPGATES_BOARD_H

#include "race/race.h"

/* Learning, that there is no track, and the end of a race are told in the place of the lap; TIME is the whole race's then. */
enum { WG_LAP, WG_TIME, WG_NEXT, WG_LAST, WG_BEST, WG_BEST3, WG_ITEMS };

/* label: empty when there is nothing to tell. tone: how the value is to look; WG_BAD: the label too */
enum { WG_PLAIN, WG_GOOD, WG_BAD };
typedef struct { char label[16], value[12]; int tone; } wg_told;
#define WG_RACED 3              /* races told below each other */
typedef struct { wg_told race, total, best; } wg_raced;

/* raced: the last races flown to the end, the first of them first; one whose finish is still told is not among them. news: something to be glad of, for a while */
typedef struct { wg_told item[WG_ITEMS]; wg_raced raced[WG_RACED]; wg_told news; } wg_board;

/* As it stands at ms. */
void wg_board_make(const wg_race *r, int64_t ms, wg_board *out);

#endif

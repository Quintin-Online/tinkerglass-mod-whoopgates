/*
 * looks.h — how what is told of a race looks: a box for the lap, one for the times of those before, one for each race flown before, one for news, and one for the gate after the next one.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LOOKS_H
#define WHOOPGATES_LOOKS_H

#include "draw/canvas.h"
#include "race/board.h"

#define WG_LOOK_WIDE 220        /* a box, pixels */
#define WG_LOOK_HIGH 176        /* at most */
#define WG_LOOK_RACE_HIGH(rows) (56 + 40 * (rows))      /* that of a race or a game flown before, with so many lines below its number */
#define WG_LOOK_STRIP_HIGH 56   /* one with a single line */
#define WG_LOOK_APART 10        /* between two below each other */
#define WG_LOOK_RACES_HIGH (WG_RACED * (WG_LOOK_RACE_HIGH(2) + WG_LOOK_APART) - WG_LOOK_APART)
_Static_assert(WG_LOOK_STRIP_HIGH + WG_RACED * (WG_LOOK_APART + WG_LOOK_RACE_HIGH(1)) <= WG_LOOK_RACES_HIGH, "or the gate after the next one and the games");

/* A box in the canvas's upper left corner, or none when there is nothing to tell; the lap's is without its time, which runs. */
void wg_look_lap(const wg_board *b, const wg_canvas *c);
void wg_look_times(const wg_board *b, const wg_canvas *c);

/* The gate after the next one, then the races or games flown before, a box each, below each other from the canvas's upper left corner on; all: every one told, else only the last. */
void wg_look_races(const wg_board *b, int all, const wg_canvas *c);

void wg_look_news(const wg_board *b, const wg_canvas *c);

/* The lap's time, in its box at x, y. */
void wg_look_time(const wg_board *b, const wg_canvas *c, int x, int y);

#endif

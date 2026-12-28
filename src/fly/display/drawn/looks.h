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
#define WG_LOOK_RACE_HIGH 136   /* that of a race flown before */
#define WG_LOOK_STRIP_HIGH 56   /* one with a single line */
#define WG_LOOK_APART 10        /* between two below each other */
#define WG_LOOK_RACES_HIGH (WG_RACED * (WG_LOOK_RACE_HIGH + WG_LOOK_APART) - WG_LOOK_APART)

/* A box in the canvas's upper left corner, or none when there is nothing to tell; the lap's is without its time, which runs. */
void wg_look_lap(const wg_board *b, const wg_canvas *c);
void wg_look_times(const wg_board *b, const wg_canvas *c);

/* The races flown before, a box each, below each other from the canvas's upper left corner on; all: every one told, else only the last. */
void wg_look_races(const wg_board *b, int all, const wg_canvas *c);

void wg_look_news(const wg_board *b, const wg_canvas *c);
void wg_look_then(const wg_board *b, const wg_canvas *c);

/* The lap's time, in its box at x, y. */
void wg_look_time(const wg_board *b, const wg_canvas *c, int x, int y);

#endif

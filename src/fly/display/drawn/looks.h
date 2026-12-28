/*
 * looks.h — how what is told of a race looks: a box for the lap, and one for the times of those before.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LOOKS_H
#define WHOOPGATES_LOOKS_H

#include "draw/neon.h"
#include "race/board.h"

#define WG_LOOK_WIDE 220        /* a box, pixels */
#define WG_LOOK_HIGH 176        /* at most */

/* A box in the canvas's upper left corner, or none when there is nothing to tell; the lap's is without its time, which runs. */
void wg_look_lap(const wg_board *b, const wg_canvas *c);
void wg_look_times(const wg_board *b, const wg_canvas *c);

/* The lap's time, in its box at x, y. */
void wg_look_time(const wg_board *b, const wg_canvas *c, int x, int y);

#endif

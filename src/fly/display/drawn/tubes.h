/*
 * tubes.h — the gates' tubes over the picture, each where its marker's track has it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_TUBES_H
#define WHOOPGATES_TUBES_H

#include "draw/canvas.h"
#include "fly/follow/flight.h"

/* Draws the gates as they stand at ms; dx, dy: from a pixel of the picture to its place on the canvas, beside which nothing is drawn. How many. */
int wg_tubes_draw(const wg_flight *f, int64_t ms, const wg_canvas *c, int dx, int dy);

#endif

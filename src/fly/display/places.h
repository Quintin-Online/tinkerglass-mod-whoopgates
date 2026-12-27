/*
 * places.h — what is told of a race, on the panel: where each thing stands, and how it looks.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PLACES_H
#define WHOOPGATES_PLACES_H

#include "draw/neon.h"
#include "race/board.h"

/* In two boxes at the panel's upper corners: beside a 4:3 picture in its black bars. */
void wg_places_draw(const wg_board *b, const wg_canvas *c);

#endif

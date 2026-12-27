/*
 * places.h — where on the panel each thing told of a race stands.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PLACES_H
#define WHOOPGATES_PLACES_H

#include "draw/neon.h"
#include "race/board.h"

/* The upper left corner of each, on a panel of 1920 x 1080; on a narrower one those in the right half keep their distance from its right edge. */
typedef struct { struct { int x, y; } at[WG_ITEMS]; } wg_places;

/* In the black bars beside a 4:3 picture, above what the drones and the goggles show there. */
extern const wg_places wg_places_usual;

void wg_places_draw(const wg_places *p, const wg_board *b, const wg_canvas *c);

#endif

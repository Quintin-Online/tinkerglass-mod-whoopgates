/*
 * places.h — what is told of a race, on the panel: where its boxes stand; they are drawn once and kept.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_PLACES_H
#define WHOOPGATES_PLACES_H

#include "fly/display/drawn/looks.h"

/* A box as it was drawn last. */
typedef struct { uint32_t px[WG_LOOK_HIGH][WG_LOOK_WIDE]; uint8_t tiles[WG_TILES(WG_LOOK_HIGH)][WG_TILES(WG_LOOK_WIDE)]; } wg_place;

/* As many of them as there is room for below each other. */
typedef struct { uint32_t px[WG_LOOK_RACES_HIGH][WG_LOOK_WIDE]; uint8_t tiles[WG_TILES(WG_LOOK_RACES_HIGH)][WG_TILES(WG_LOOK_WIDE)]; } wg_column;

/* All of them, without the time that runs, and what they tell, of all the races or only the last: when that changes they are drawn anew. All zero: they tell nothing */
typedef struct { wg_board told; int all; wg_place lap, times; wg_column races; } wg_places;

/* At the panel's upper corners: beside a 4:3 picture in its black bars. beside: how wide such a bar is, pixels: without room there only the last race is told of those before. */
void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c, int beside);

#endif

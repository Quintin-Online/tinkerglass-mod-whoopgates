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

/* Both, without the time that runs, and what they tell: when that changes they are drawn anew. All zero: they tell nothing */
typedef struct { wg_board told; wg_place lap, times; } wg_places;

/* At the panel's upper corners: beside a 4:3 picture in its black bars. */
void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c);

#endif

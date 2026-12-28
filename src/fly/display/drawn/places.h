/*
 * places.h — what is told of a race, on the panel: where its boxes stand; they are drawn once and kept, those beside the picture on the canvas too.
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

typedef struct { uint32_t px[WG_LOOK_STRIP_HIGH][WG_LOOK_WIDE]; uint8_t tiles[WG_TILES(WG_LOOK_STRIP_HIGH)][WG_TILES(WG_LOOK_WIDE)]; } wg_strip;

/* All of them, without the time that runs, and what they tell, of all the races or only the last: what changes is drawn anew.
 * stay: all but the lap are kept on the canvas; mark: what with last (wg_canvas_keep). All zero: they tell nothing */
typedef struct { wg_board told; int all, stay; uint8_t mark; wg_place lap, times; wg_column races; wg_strip news, then; } wg_places;

/* Before the gates are drawn: what is to be told, NULL: nothing. left, right: how wide the black bars beside the picture are, pixels: without room in the left one only the last race is told of those before.
 * Beside the picture all but the lap is put on the canvas and stays, until something else is to be told. */
void wg_places_begin(wg_places *p, const wg_board *b, const wg_canvas *c, int left, int right);

/* After them: the rest of it. At the panel's upper corners, beside a 4:3 picture in its black bars. */
void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c);

/* What of them is kept on the canvas is wiped. */
void wg_places_leave(wg_places *p, const wg_canvas *c);

#endif

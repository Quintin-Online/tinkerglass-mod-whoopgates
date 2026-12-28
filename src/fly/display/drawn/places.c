// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/places.h"

#include <string.h>

#include "draw/stamp.h"

#define ASIDE 10                /* pixels from the panel's side */
#define TOP 30

static wg_canvas canvas_of(wg_place *p) { return (wg_canvas){ p->px[0], p->tiles[0], WG_LOOK_WIDE, WG_LOOK_HIGH }; }

/* Draws the boxes anew when what they tell is not what they told. */
static void renew(wg_places *p, const wg_board *b, const wg_canvas *lap, const wg_canvas *times) {
    wg_board told = *b;
    memset(told.item[WG_TIME].value, 0, sizeof told.item[WG_TIME].value);
    if (!memcmp(&told, &p->told, sizeof told)) return;
    p->told = told;
    wg_canvas_wipe(lap);
    wg_canvas_wipe(times);
    wg_look_lap(b, lap);
    wg_look_times(b, times);
}

void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c) {
    const wg_canvas lap = canvas_of(&p->lap), times = canvas_of(&p->times);
    renew(p, b, &lap, &times);
    wg_stamp(c, &lap, ASIDE, TOP);
    wg_stamp(c, &times, c->w - ASIDE - WG_LOOK_WIDE, TOP);
    wg_look_time(b, c, ASIDE, TOP);
}

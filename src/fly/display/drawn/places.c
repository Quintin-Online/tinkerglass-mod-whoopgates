// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/places.h"

#include <string.h>

#include "draw/stamp.h"

#define ASIDE 10                /* pixels from the panel's side */
#define TOP 30
#define RACES_TOP (TOP + WG_LOOK_HIGH + WG_LOOK_APART)

/* The boxes as they are kept. */
typedef struct { wg_canvas lap, times, races; } canvases;

static canvases canvases_of(wg_places *p) {
    return (canvases){
        .lap = { p->lap.px[0], p->lap.tiles[0], WG_LOOK_WIDE, WG_LOOK_HIGH },
        .times = { p->times.px[0], p->times.tiles[0], WG_LOOK_WIDE, WG_LOOK_HIGH },
        .races = { p->races.px[0], p->races.tiles[0], WG_LOOK_WIDE, WG_LOOK_RACES_HIGH },
    };
}

static void draw(const wg_board *b, int all, const canvases *to) {
    wg_canvas_wipe(&to->lap);
    wg_canvas_wipe(&to->times);
    wg_canvas_wipe(&to->races);
    wg_look_lap(b, &to->lap);
    wg_look_times(b, &to->times);
    wg_look_races(b, all, &to->races);
}

/* Draws the boxes anew when what they tell is not what they told. */
static void renew(wg_places *p, const wg_board *b, int all, const canvases *to) {
    wg_board told = *b;
    memset(told.item[WG_TIME].value, 0, sizeof told.item[WG_TIME].value);
    if (all == p->all && !memcmp(&told, &p->told, sizeof told)) return;
    p->told = told;
    p->all = all;
    draw(b, all, to);
}

void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c, int beside) {
    const canvases kept = canvases_of(p);
    renew(p, b, beside >= ASIDE + WG_LOOK_WIDE, &kept);
    wg_stamp(c, &kept.lap, ASIDE, TOP);
    wg_stamp(c, &kept.times, c->w - ASIDE - WG_LOOK_WIDE, TOP);
    wg_stamp(c, &kept.races, ASIDE, RACES_TOP);
    wg_look_time(b, c, ASIDE, TOP);
}

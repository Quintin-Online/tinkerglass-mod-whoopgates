// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/overlay.h"

#include <stdlib.h>

#include "fly/display/drawn/countdown.h"
#include "fly/display/drawn/heading.h"
#include "fly/display/drawn/numbers.h"
#include "fly/display/drawn/places.h"
#include "fly/display/drawn/tubes.h"
#include "fly/run/clock.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

void wg_overlay_place(wg_overlay *o, int place) {
    o->place = place;
    if (o->pane) wg_pane_place(o->pane, place);
}

void wg_overlay_close(wg_overlay *o) {
    if (o->pane) wg_pane_close(o->pane);
    wg_places_leave(&o->places, &o->canvas);
    free(o->canvas.px);
    free(o->canvas.tiles);
    o->pane = NULL;
    o->canvas = (wg_canvas){ 0 };
    o->lit = o->shown = 0;
}

int wg_overlay_fit(wg_overlay *o, int w, int h) {
    if (o->canvas.w == w && o->canvas.h == h) return 0;
    wg_overlay_close(o);
    o->canvas = (wg_canvas){ calloc((size_t)w * (size_t)h, sizeof(uint32_t)), calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1), w, h };
    if (o->canvas.px && o->canvas.tiles) o->pane = wg_pane_open(w, h, o->place);
    return o->pane ? 0 : -1;
}

/* What is on the canvas goes to the panel: so many gates, and whether there is anything. */
static void show(wg_overlay *o, int gates, int lit, wg_cost *cost) {
    if (!lit && !o->lit) return;                /* nothing there and nothing to take away */
    const double from = wg_clock_now();
    if (wg_pane_show(o->pane, &o->canvas, cost) == 0) { o->shown = gates; o->lit = lit; }
    wg_cost_add(cost, WG_SHOW, wg_clock_now() - from);
}

void wg_overlay_draw(wg_overlay *o, const wg_flight *f, const wg_video *v, const wg_shown_race *race, wg_cost *cost) {
    const double from = wg_clock_now();
    double at = wg_cost_mark(cost);
    wg_canvas_wipe(&o->canvas);
    at = wg_cost_part(cost, WG_WIPE, at);
    const int64_t seen = tgc_mono_ms() + TG_FLY_AHEAD_MS + (int64_t)(cost->usual[WG_DRAW] + cost->usual[WG_SHOW]);
    wg_places_begin(&o->places, race->board, &o->canvas, v->dx, o->canvas.w - v->dx - v->w);
    const int gates = wg_tubes_draw(f, seen, &o->canvas, v->dx, v->dy);
    if (race->signs) wg_numbers_draw(f, seen, race->signs, &o->canvas, v->dx, v->dy);
    const wg_box picture = wg_flight_box(f, o->canvas.w, o->canvas.h, v->dx, v->dy);
    wg_countdown_draw(race->calls, &o->canvas, picture);
    if (race->heading) wg_heading_draw(race->heading, &o->canvas, picture);
    if (race->menu) wg_canvas_cut(&o->canvas, *race->menu);
    if (race->board) wg_places_draw(&o->places, race->board, &o->canvas);
    wg_cost_part(cost, WG_TUBES, at);
    wg_cost_add(cost, WG_DRAW, wg_clock_now() - from);
    show(o, gates, gates || race->board || race->heading, cost);
}

void wg_overlay_clear(wg_overlay *o, wg_cost *cost) {
    if (!o->lit) return;
    wg_canvas_wipe(&o->canvas);
    wg_places_leave(&o->places, &o->canvas);
    show(o, 0, 0, cost);
}

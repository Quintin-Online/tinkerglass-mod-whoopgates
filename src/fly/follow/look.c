// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/look.h"

#include <stdlib.h>

#include "fly/run/clock.h"
#include "see/picture/torn.h"

#define WHOLE_EVERY 3           /* so many searches, one at full size: the others, at half of it, do not find a marker far away. */

int wg_look_open(wg_look *l) {
    *l = (wg_look){ .panel = wg_panel_open() };
    if (!l->panel) return -1;
    l->finder = wg_finder_open(1);
    if (l->finder) return 0;
    wg_look_close(l);
    return -2;
}

void wg_look_close(wg_look *l) {
    if (l->finder) wg_finder_close(l->finder);
    if (l->panel) wg_panel_close(l->panel);
    free(l->room);
    *l = (wg_look){ 0 };
}

/* Room for what a search reads of the picture: all of it, and twice the rows that tell whether that is torn. It grows with the picture. NULL: no memory */
static uint8_t *room_for(wg_look *l, const wg_video *v) {
    const size_t need = (size_t)v->w * (size_t)(v->h + 2 * WG_TORN_ROWS(v->h));
    if (need <= l->size) return l->room;
    free(l->room);
    l->room = malloc(need);
    l->size = l->room ? need : 0;
    return l->room;
}

/* The markers in the whole picture; copy: room_for's. 0, or -1 when it cannot be read. */
static int search_full(wg_look *l, const wg_video *v, uint8_t *copy, wg_sighting *out) {
    uint8_t *before = copy + (size_t)v->w * (size_t)v->h, *after = before + (size_t)v->w * WG_TORN_ROWS(v->h);
    if (wg_torn_rows(l->panel, v, before) < 0) return -1;
    const double copying = wg_clock_now();
    if (wg_panel_copy(l->panel, v, 0, 0, v->w, v->h, copy, v->w) < 0) return -1;
    out->copy_ms = wg_clock_now() - copying;
    if (wg_torn_rows(l->panel, v, after) < 0) return -1;
    out->torn = wg_torn(before, copy, after, v->w, v->h);
    out->n = wg_find(l->finder, copy, v->w, v->h, v->w, out->mark, WG_MARKS);
    return 0;
}

/* The same at half its size, without a copy of it. */
static int search_half(wg_look *l, const wg_video *v, uint8_t *half, wg_sighting *out) {
    const double copying = wg_clock_now();
    if (wg_panel_half(l->panel, v, half) < 0) return -1;
    out->copy_ms = wg_clock_now() - copying;
    out->n = wg_find_half(l->finder, half, v->w / 2, v->h / 2, out->mark, WG_MARKS);
    return 0;
}

int wg_look_take(wg_look *l, wg_sighting *out) {
    wg_video v;
    if (wg_panel_look(l->panel, &v) < 0 || !room_for(l, &v)) return -1;
    *out = (wg_sighting){ .w = v.w, .h = v.h, .half = l->turn != 0 };
    l->turn = (l->turn + 1) % WHOLE_EVERY;
    const double from = wg_clock_busy(), began = wg_clock_now();
    if ((out->half ? search_half : search_full)(l, &v, l->room, out) < 0) return -1;
    out->took_ms = wg_clock_busy() - from;
    out->all_ms = wg_clock_now() - began;
    return 0;
}

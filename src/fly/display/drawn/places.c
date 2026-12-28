// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/places.h"

#include <string.h>

#include "draw/stamp.h"

#define ASIDE 10                /* pixels from the panel's side */
#define TOP 30
#define FIRST_MARK (WG_DRAWN + 1)       /* they take turns: what is kept has another mark than what was before (wg_canvas_keep) */
#define OTHER_MARK (WG_DRAWN + 2)
#define SECOND_TOP (TOP + WG_LOOK_HIGH + WG_LOOK_APART)         /* below the lap the races, or in a game the gate after the next one; below the times the news */
_Static_assert(SECOND_TOP / WG_TILE >= WG_TILES(TOP + WG_LOOK_HIGH), "the lap's box, drawn for each picture, shares no tile with the races, which stay");

/* The boxes as they are kept. */
typedef struct { wg_canvas lap, times, races, news, then; } canvases;

static canvases canvases_of(wg_places *p) {
    return (canvases){
        .lap = { p->lap.px[0], p->lap.tiles[0], WG_LOOK_WIDE, WG_LOOK_HIGH },
        .times = { p->times.px[0], p->times.tiles[0], WG_LOOK_WIDE, WG_LOOK_HIGH },
        .races = { p->races.px[0], p->races.tiles[0], WG_LOOK_WIDE, WG_LOOK_RACES_HIGH },
        .news = { p->news.px[0], p->news.tiles[0], WG_LOOK_WIDE, WG_LOOK_STRIP_HIGH },
        .then = { p->then.px[0], p->then.tiles[0], WG_LOOK_WIDE, WG_LOOK_STRIP_HIGH },
    };
}

/* Takes over what is told now. Whether that is something else. */
static int other(void *told, const void *now, size_t n) {
    if (!memcmp(told, now, n)) return 0;
    memcpy(told, now, n);
    return 1;
}

/* Draws the lap's box anew when what it tells, but for its time, is not what it told. */
static void renew_lap(wg_places *p, const wg_board *b, const canvases *to) {
    wg_told now[WG_LAST];
    memcpy(now, b->item, sizeof now);
    memset(now[WG_TIME].value, 0, sizeof now[WG_TIME].value);
    if (!other(p->told.item, now, sizeof now)) return;
    wg_canvas_wipe(&to->lap);
    wg_look_lap(b, &to->lap);
}

/* The same for all the others. 1: they are drawn anew. */
static int renew_long(wg_places *p, const wg_board *b, int all, const canvases *to) {
    const int times = other(&p->told.item[WG_LAST], &b->item[WG_LAST], (WG_ITEMS - WG_LAST) * sizeof *b->item), races = other(p->told.raced, b->raced, sizeof b->raced), news = other(&p->told.news, &b->news, sizeof b->news), then = other(&p->told.then, &b->then, sizeof b->then);
    if (!times && !races && !news && !then && all == p->all) return 0;
    p->all = all;
    wg_canvas_wipe(&to->times);
    wg_canvas_wipe(&to->races);
    wg_canvas_wipe(&to->news);
    wg_canvas_wipe(&to->then);
    wg_look_times(b, &to->times);
    wg_look_races(b, all, &to->races);
    wg_look_news(b, &to->news);
    wg_look_then(b, &to->then);
    return 1;
}

/* Where the box at the panel's right side begins, x. */
static int right_of(const wg_canvas *c) { return c->w - ASIDE - WG_LOOK_WIDE; }

/* Whether no tile has both a box and the picture, where the gates are drawn. */
static int apart(const wg_canvas *c, int left, int right) {
    return left >= WG_TILES(ASIDE + WG_LOOK_WIDE) * WG_TILE && c->w - right <= right_of(c) / WG_TILE * WG_TILE;
}

/* mark: as wg_canvas_keep. */
static void put(const wg_canvas *c, const wg_canvas *box, int x, int y, uint8_t mark) {
    wg_stamp(c, box, x, y);
    wg_canvas_keep(c, (wg_box){ x, y, x + box->w, y + box->h }, mark);
}

/* All but the lap: what stays the same for long. */
static void put_long(const wg_canvas *c, const canvases *kept, uint8_t mark) {
    put(c, &kept->times, right_of(c), TOP, mark);
    put(c, &kept->races, ASIDE, SECOND_TOP, mark);
    put(c, &kept->news, right_of(c), SECOND_TOP, mark);
    put(c, &kept->then, ASIDE, SECOND_TOP, mark);
}

static void stay(wg_places *p, const wg_canvas *c, const canvases *kept) {
    p->mark = p->mark == FIRST_MARK ? OTHER_MARK : FIRST_MARK;
    put_long(c, kept, p->mark);
    p->stay = 1;
}

void wg_places_leave(wg_places *p, const wg_canvas *c) {
    if (p->stay) wg_canvas_drop(c);
    p->stay = 0;
}

void wg_places_begin(wg_places *p, const wg_board *b, const wg_canvas *c, int left, int right) {
    const canvases kept = canvases_of(p);
    const int can_stay = b && apart(c, left, right), anew = b && renew_long(p, b, left >= ASIDE + WG_LOOK_WIDE, &kept);
    if (b) renew_lap(p, b, &kept);
    if (anew || !can_stay) wg_places_leave(p, c);
    if (can_stay && !p->stay) stay(p, c, &kept);
}

void wg_places_draw(wg_places *p, const wg_board *b, const wg_canvas *c) {
    const canvases kept = canvases_of(p);
    wg_stamp(c, &kept.lap, ASIDE, TOP);
    if (!p->stay) put_long(c, &kept, WG_DRAWN);
    wg_look_time(b, c, ASIDE, TOP);
}

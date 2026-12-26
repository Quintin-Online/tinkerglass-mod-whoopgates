// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/search.h"

#include <pthread.h>
#include <stdlib.h>

#include "app.h"
#include "fly/run/clock.h"
#include "see/picture/panel.h"
#include "see/picture/torn.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define WHOLE_EVERY 3           /* so many searches, one at full size: the others, at half of it, do not find a marker far away. */

struct wg_search {
    pthread_t thread;
    pthread_mutex_t lock;
    int fresh;                  /* under lock */
    wg_sighting last;           /* under lock */
    wg_panel *panel;
    wg_finder *finder;
    int turn;                   /* searches so far, up to WHOLE_EVERY */
};

/* Room for what a search reads of the picture: all of it, and twice the rows that tell whether that is torn. It grows with the picture. NULL: no memory */
static uint8_t *room_for(const wg_video *v, uint8_t **room, size_t *size) {
    const size_t need = (size_t)v->w * (size_t)(v->h + 2 * WG_TORN_ROWS(v->h));
    if (need <= *size) return *room;
    free(*room);
    *room = malloc(need);
    *size = *room ? need : 0;
    return *room;
}

/* The markers in the whole picture; copy: room_for's. 0, or -1 when it cannot be read. */
static int search_full(wg_search *s, const wg_video *v, uint8_t *copy, wg_sighting *out) {
    uint8_t *before = copy + (size_t)v->w * (size_t)v->h, *after = before + (size_t)v->w * WG_TORN_ROWS(v->h);
    if (wg_torn_rows(s->panel, v, before) < 0) return -1;
    const double copying = wg_clock_now();
    if (wg_panel_copy(s->panel, v, 0, 0, v->w, v->h, copy, v->w) < 0) return -1;
    out->copy_ms = wg_clock_now() - copying;
    if (wg_torn_rows(s->panel, v, after) < 0) return -1;
    out->torn = wg_torn(before, copy, after, v->w, v->h);
    out->n = wg_find(s->finder, copy, v->w, v->h, v->w, out->mark, WG_MARKS);
    return 0;
}

/* The same at half its size, without a copy of it. */
static int search_half(wg_search *s, const wg_video *v, uint8_t *half, wg_sighting *out) {
    const double copying = wg_clock_now();
    if (wg_panel_half(s->panel, v, half) < 0) return -1;
    out->copy_ms = wg_clock_now() - copying;
    out->n = wg_find_half(s->finder, half, v->w / 2, v->h / 2, out->mark, WG_MARKS);
    return 0;
}

/* 0, or -1 when there is no picture */
static int look(wg_search *s, uint8_t **room, size_t *size, wg_sighting *out) {
    wg_video v;
    if (wg_panel_look(s->panel, &v) < 0 || !room_for(&v, room, size)) return -1;
    *out = (wg_sighting){ .w = v.w, .h = v.h, .half = s->turn != 0 };
    s->turn = (s->turn + 1) % WHOLE_EVERY;
    const double from = wg_clock_busy(), began = wg_clock_now();
    if ((out->half ? search_half : search_full)(s, &v, *room, out) < 0) return -1;
    out->took_ms = wg_clock_busy() - from;
    out->all_ms = wg_clock_now() - began;
    return 0;
}

static void *work(void *arg) {
    wg_search *s = arg;
    uint8_t *room = NULL;
    size_t size = 0;
    for (;;) {
        wg_sighting now;
        if (look(s, &room, &size, &now) < 0) { tgc_sleep_ms(WG_NO_PICTURE_MS); continue; }
        pthread_mutex_lock(&s->lock);
        s->last = now;
        s->fresh = 1;
        pthread_mutex_unlock(&s->lock);
        tgc_sleep_ms((int)(now.took_ms * (100 - TG_FLY_SEARCH_PCT) / TG_FLY_SEARCH_PCT) + 1);
    }
    return NULL;
}

wg_search *wg_search_begin(void) {
    wg_search *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    pthread_mutex_init(&s->lock, NULL);
    s->panel = wg_panel_open();
    s->finder = s->panel ? wg_finder_open(1) : NULL;
    if (s->finder && pthread_create(&s->thread, NULL, work, s) == 0) return s;
    if (s->panel) tgc_log('E', WG_APP, "cannot search the picture: no memory or no thread");
    if (s->finder) wg_finder_close(s->finder);
    if (s->panel) wg_panel_close(s->panel);
    pthread_mutex_destroy(&s->lock);
    free(s);
    return NULL;
}

int wg_search_take(wg_search *s, wg_sighting *out) {
    if (pthread_mutex_trylock(&s->lock)) return 0;         /* it is just being written, by a thread that may have to wait for a core: the next picture takes it */
    int fresh = s->fresh;
    if (fresh) *out = s->last;
    s->fresh = 0;
    pthread_mutex_unlock(&s->lock);
    return fresh;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/search.h"

#include <pthread.h>
#include <stdlib.h>

#include "app.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

struct wg_search {
    pthread_t thread;
    pthread_mutex_t lock;
    int fresh;                  /* under lock */
    wg_sighting last;           /* under lock */
    wg_look look;
};

static void hand_over(wg_search *s, const wg_sighting *now) {
    pthread_mutex_lock(&s->lock);
    s->last = *now;
    s->fresh = 1;
    pthread_mutex_unlock(&s->lock);
}

static void *work(void *arg) {
    wg_search *s = arg;
    for (;;) {
        wg_sighting now;
        if (wg_look_take(&s->look, &now) < 0) { tgc_sleep_ms(WG_NO_PICTURE_MS); continue; }
        hand_over(s, &now);
        tgc_sleep_ms((int)(now.took_ms * (100 - TG_FLY_SEARCH_PCT) / TG_FLY_SEARCH_PCT) + 1);
    }
    return NULL;
}

wg_search *wg_search_begin(void) {
    wg_search *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    pthread_mutex_init(&s->lock, NULL);
    const int opened = wg_look_open(&s->look);
    if (!opened && pthread_create(&s->thread, NULL, work, s) == 0) return s;
    if (opened != -1) tgc_log('E', WG_APP, "cannot search the picture: no memory or no thread");
    if (!opened) wg_look_close(&s->look);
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

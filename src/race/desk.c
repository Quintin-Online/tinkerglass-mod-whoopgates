// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/desk.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "app.h"
#include "config/setting.h"
#include "race/saved.h"
#include "tgc.h"

#define LOOK_MS 500             /* a switch is heard after so long at most */

static const char *const keys[WG_SWITCHES] = { [WG_LEARN] = "learn", [WG_TIMER] = "timer", [WG_NUMBERS] = "numbers" };

/* lock: all below it. learned: Learn track is told as off, until its setting is; to_save: route is */
struct wg_desk {
    char folder[TGC_PATH_MAX];
    void (*learn_first)(void);
    pthread_t thread;
    pthread_cond_t woken;
    pthread_mutex_t lock;
    int on[WG_SWITCHES], has_track, learned, to_save, ended;
    wg_route route;
};

static void save(const wg_desk *d, const wg_route *r) {
    if (wg_route_save(d->folder, r) < 0) tgc_log('E', WG_APP, "the track cannot be saved: %s", strerror(errno));
    if (wg_setting_save(keys[WG_LEARN], 0) < 0) tgc_log('E', WG_APP, "Learn track cannot be switched off: %s", strerror(errno));
}

/* Whether the timer goes on with these switches and has no track to go over. */
static int needs_track(const wg_desk *d, const int on[WG_SWITCHES]) { return on[WG_TIMER] && !d->on[WG_TIMER] && !on[WG_LEARN] && !d->has_track; }

static void switch_learn_on(const wg_desk *d) {
    if (wg_setting_save(keys[WG_LEARN], 1) < 0) tgc_log('E', WG_APP, "Learn track cannot be switched on: %s", strerror(errno));
    d->learn_first();
}

/* What is told of the switches is saved before. */
static void look(wg_desk *d) {
    int on[WG_SWITCHES];
    wg_settings(WG_SWITCHES, keys, on);
    pthread_mutex_lock(&d->lock);
    const int first = needs_track(d, on);
    pthread_mutex_unlock(&d->lock);
    if (first) { switch_learn_on(d); on[WG_LEARN] = 1; }
    pthread_mutex_lock(&d->lock);
    if (!on[WG_LEARN]) d->learned = 0;
    if (d->learned) on[WG_LEARN] = 0;
    memcpy(d->on, on, sizeof on);
    pthread_mutex_unlock(&d->lock);
}

/* With the lock: until there is something to save, or it is time to look again, or to end. */
static void wait_a_while(wg_desk *d) {
    struct timespec until;
    clock_gettime(CLOCK_MONOTONIC, &until);
    until.tv_nsec += LOOK_MS * 1000000L;
    until.tv_sec += until.tv_nsec / 1000000000L;
    until.tv_nsec %= 1000000000L;
    if (!d->to_save && !d->ended) pthread_cond_timedwait(&d->woken, &d->lock, &until);
}

static void *work(void *desk) {
    wg_desk *d = desk;
    pthread_mutex_lock(&d->lock);
    while (d->to_save || !d->ended) {
        const int saving = d->to_save;
        const wg_route route = d->route;
        d->to_save = 0;
        pthread_mutex_unlock(&d->lock);
        if (saving) save(d, &route);
        look(d);
        pthread_mutex_lock(&d->lock);
        wait_a_while(d);
    }
    pthread_mutex_unlock(&d->lock);
    return NULL;
}

wg_desk *wg_desk_open(const char *folder, wg_route *saved, void (*learn_first)(void)) {
    wg_desk *d = calloc(1, sizeof *d);
    if (!d) return NULL;
    const int found = wg_route_load(folder, saved);
    if (found < 0) tgc_log('W', WG_APP, "the saved track cannot be read");
    d->has_track = found > 0;
    d->learn_first = learn_first;
    snprintf(d->folder, sizeof d->folder, "%s", folder);
    pthread_condattr_t clock;
    pthread_condattr_init(&clock);
    pthread_condattr_setclock(&clock, CLOCK_MONOTONIC);
    pthread_cond_init(&d->woken, &clock);
    pthread_mutex_init(&d->lock, NULL);
    if (pthread_create(&d->thread, NULL, work, d) == 0) return d;
    free(d);
    return NULL;
}

void wg_desk_switches(wg_desk *d, int on[WG_SWITCHES]) {
    if (pthread_mutex_trylock(&d->lock)) return;
    memcpy(on, d->on, sizeof d->on);
    pthread_mutex_unlock(&d->lock);
}

void wg_desk_learned(wg_desk *d, const wg_route *r) {
    pthread_mutex_lock(&d->lock);
    d->route = *r;
    d->to_save = d->learned = d->has_track = 1;
    d->on[WG_LEARN] = 0;
    pthread_cond_signal(&d->woken);
    pthread_mutex_unlock(&d->lock);
}

void wg_desk_close(wg_desk *d) {
    pthread_mutex_lock(&d->lock);
    d->ended = 1;
    pthread_cond_signal(&d->woken);
    pthread_mutex_unlock(&d->lock);
    pthread_join(d->thread, NULL);
    free(d);
}

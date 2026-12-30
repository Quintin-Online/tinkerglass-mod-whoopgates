// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/desk.h"

#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "config/setting.h"
#include "log/log.h"
#include "race/track/saved.h"
#include "screens/shared/menu.h"
#include "text/write.h"
#include "tgc.h"

#define LOOK_MS 100             /* a switch is heard, and the menu seen, after so long at most */

enum { LEARN, GAME, LAPS, NUMBERS, KEYS };
static const char *const keys[KEYS] = { [LEARN] = "learn", [GAME] = "game", [LAPS] = "laps", [NUMBERS] = "numbers" };

/* lock: all below it. learned: Learn track is told as off, until its setting is; to_save: route is, records_to_save: records are */
struct wg_desk {
    char folder[TGC_PATH_MAX];
    pthread_t thread;
    pthread_cond_t woken;
    pthread_mutex_t lock;
    wg_switches now;
    int learned, to_save, records_to_save, ended;
    wg_route route;
    wg_records records;
};

static void save(const wg_desk *d, const wg_route *r) {
    if (wg_route_save(d->folder, r) < 0) wg_log_error("the track cannot be saved: %s", strerror(errno));
    if (wg_setting_save(keys[LEARN], 0) < 0) wg_log_error("Learn track cannot be switched off: %s", strerror(errno));
}

static wg_switches read_switches(void) {
    wg_switches now;
    wg_value is[KEYS];
    now.menu = wg_menu_look(&now.menu_at);          /* before the settings: when it is closed, they are what was chosen in it */
    wg_settings(KEYS, keys, is);
    now.learn = wg_is_on(is[LEARN]);
    now.numbers = wg_is_on(is[NUMBERS]);
    now.game = wg_game_of(is[GAME], is[LAPS]);
    return now;
}

static void save_records(const wg_desk *d, const wg_records *r) {
    if (wg_records_save(d->folder, r) < 0) wg_log_error("the records cannot be saved: %s", strerror(errno));
}

static void look(wg_desk *d) {
    wg_switches now = read_switches();
    pthread_mutex_lock(&d->lock);
    if (!now.learn) d->learned = 0;
    if (d->learned) now.learn = 0;
    d->now = now;
    pthread_mutex_unlock(&d->lock);
}

/* With the lock: until there is something to save, or it is time to look again, or to end. */
static void wait_a_while(wg_desk *d) {
    struct timespec until;
    clock_gettime(CLOCK_MONOTONIC, &until);
    until.tv_nsec += LOOK_MS * 1000000L;
    until.tv_sec += until.tv_nsec / 1000000000L;
    until.tv_nsec %= 1000000000L;
    if (!d->to_save && !d->records_to_save && !d->ended) pthread_cond_timedwait(&d->woken, &d->lock, &until);
}

static void *work(void *desk) {
    wg_desk *d = desk;
    pthread_mutex_lock(&d->lock);
    while (d->to_save || d->records_to_save || !d->ended) {
        const int saving = d->to_save, saving_records = d->records_to_save;
        const wg_route route = d->route;
        const wg_records records = d->records;
        d->to_save = d->records_to_save = 0;
        pthread_mutex_unlock(&d->lock);
        if (saving_records) save_records(d, &records);          /* first: no old ones are left with another track when the power goes */
        if (saving) save(d, &route);
        look(d);
        pthread_mutex_lock(&d->lock);
        wait_a_while(d);
    }
    pthread_mutex_unlock(&d->lock);
    return NULL;
}

wg_desk *wg_desk_open(const char *folder, wg_route *saved, wg_records *records) {
    wg_desk *d = calloc(1, sizeof *d);
    if (!d) return NULL;
    if (wg_route_load(folder, saved) < 0) wg_log_warning("the saved track cannot be read");
    if (wg_records_load(folder, records) < 0) wg_log_warning("the saved records cannot be read");
    wg_write(d->folder, sizeof d->folder, "%s", folder);
    pthread_condattr_t clock;
    pthread_condattr_init(&clock);
    pthread_condattr_setclock(&clock, CLOCK_MONOTONIC);
    pthread_cond_init(&d->woken, &clock);
    pthread_mutex_init(&d->lock, NULL);
    if (pthread_create(&d->thread, NULL, work, d) == 0) return d;
    free(d);
    return NULL;
}

void wg_desk_switches(wg_desk *d, wg_switches *now) {
    if (pthread_mutex_trylock(&d->lock)) return;
    *now = d->now;
    pthread_mutex_unlock(&d->lock);
}

void wg_desk_learned(wg_desk *d, const wg_route *r) {
    pthread_mutex_lock(&d->lock);
    d->route = *r;
    d->to_save = d->learned = 1;
    d->now.learn = 0;
    pthread_cond_signal(&d->woken);
    pthread_mutex_unlock(&d->lock);
}

void wg_desk_records(wg_desk *d, const wg_records *r) {
    pthread_mutex_lock(&d->lock);
    d->records = *r;
    d->records_to_save = 1;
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

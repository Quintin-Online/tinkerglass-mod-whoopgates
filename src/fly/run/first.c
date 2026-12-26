// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/first.h"

#include <errno.h>
#include <sched.h>
#include <string.h>
#include <sys/resource.h>

#include "app.h"
#include "tgc.h"

#define NICE -10                /* setpriority(2): 0 is usual, less comes earlier */
#define REST_MS 1

/* The goggles' other programs keep all four cores busy: in a flight of 2026-12-26 a picture with a gate took about 29 ms, a third of it work, and pictures come every 17 ms.
 * The least of the real-time priorities (sched(7)) comes before all ordinary threads and behind every other real-time one: the analog video's (tinkerglass, mods/analog/view/view.c:51),
 * and DJI's. */
static int real_time(void) {
    const struct sched_param least = { .sched_priority = sched_get_priority_min(SCHED_FIFO) };
    return sched_setscheduler(0, SCHED_FIFO, &least);
}

void wg_come_first(void) {
    if (real_time() == 0) { tgc_log('I', WG_APP, "following the gates comes first: real-time"); return; }
    tgc_log('W', WG_APP, "following the gates is not real-time: %s", strerror(errno));
    if (setpriority(PRIO_PROCESS, 0, NICE) < 0) tgc_log('W', WG_APP, "following the gates waits its turn: %s", strerror(errno));
}

void wg_rest(void) { tgc_sleep_ms(REST_MS); }

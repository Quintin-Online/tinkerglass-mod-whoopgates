// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/layer/ar.h"

#include <string.h>
#include <sys/system_properties.h>

#include "app.h"
#include "tgc.h"

/* init starts and stops the service by this property (as the OverLap and PC Display mods do), and tells its state in the other */
#define SWITCH "dji.arhome_service"
#define STATE "init.svc.dji_arhome"
#define STEP_MS 20

static int stopped_by_us;

static int wait_stopped(int wait_ms, const volatile sig_atomic_t *end) {
    for (;; wait_ms -= STEP_MS) {
        char now[PROP_VALUE_MAX] = "";
        if (__system_property_get(STATE, now) > 0 && !strcmp(now, "stopped")) return 0;
        if (*end) return -1;
        if (wait_ms <= 0) break;
        tgc_sleep_ms(STEP_MS);
    }
    tgc_log('E', WG_APP, "DJI's AR service does not stop");
    return -1;
}

int wg_ar_stop(int wait_ms, int ours, const volatile sig_atomic_t *end) {
    char on[PROP_VALUE_MAX] = "";
    if (__system_property_get(SWITCH, on) <= 0) {
        tgc_log('E', WG_APP, "cannot tell whether DJI's AR service runs");
        return -1;
    }
    stopped_by_us = ours;
    if (strcmp(on, "0")) {
        stopped_by_us = 1;                      /* first: a crash from now on gives it back */
        if (__system_property_set(SWITCH, "0") != 0) {
            tgc_log('E', WG_APP, "cannot stop DJI's AR service");
            stopped_by_us = ours;
            return -1;
        }
    }
    const int64_t from = tgc_mono_ms();
    if (wait_stopped(wait_ms, end) < 0) return -1;
    tgc_log('I', WG_APP, "DJI's AR service: %s, in %d ms", stopped_by_us ? "stopped by us" : "was off already", (int)(tgc_mono_ms() - from));
    return 0;
}

void wg_ar_start(void) {
    if (stopped_by_us) {
        if (__system_property_set(SWITCH, "1") == 0) tgc_log('I', WG_APP, "DJI's AR service: started again");
        else tgc_log('E', WG_APP, "cannot start DJI's AR service again: a restart of the goggles does");
    }
    stopped_by_us = 0;
}
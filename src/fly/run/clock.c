// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/clock.h"

#include <limits.h>
#include <time.h>

#include "text/number.h"
#include "tgc.h"

static double clock_ms(clockid_t clock) {
    struct timespec t;
    clock_gettime(clock, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

double wg_clock_now(void) { return clock_ms(CLOCK_MONOTONIC); }
double wg_clock_busy(void) { return clock_ms(CLOCK_THREAD_CPUTIME_ID); }

/* /proc/pid/schedstat (the kernel's Documentation/scheduler/sched-stats): ns on a core, ns waiting for one, turns. A kernel made without it has no such file;
 * one that does not count says 0 0 0 (fs/proc/base.c, proc_pid_schedstat): else a thread that asks has its first turn at least. */
double wg_clock_waited(void) {
    char path[TGC_PATH_MAX], text[96];
    const char *at = text;
    long long ran, waited, turns;
    if (tgc_read(tgc_path(path, sizeof path, "/proc/thread-self/schedstat"), text, sizeof text) < 0) return -1;
    if (wg_number(&at, 0, LLONG_MAX, &ran) < 0 || wg_number(&at, 0, LLONG_MAX, &waited) < 0 || wg_number(&at, 1, LLONG_MAX, &turns) < 0) return -1;
    return (double)waited / 1e6;
}

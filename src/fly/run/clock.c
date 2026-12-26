// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/clock.h"

#include <stdio.h>
#include <time.h>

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
    long long waited, turns;
    if (tgc_read(tgc_path(path, sizeof path, "/proc/thread-self/schedstat"), text, sizeof text) < 0) return -1;
    if (sscanf(text, "%*d %lld %lld", &waited, &turns) != 2 || !turns) return -1;
    return (double)waited / 1e6;
}

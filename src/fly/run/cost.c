// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/cost.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app.h"
#include "tgc.h"

static double clock_ms(clockid_t clock) {
    struct timespec t;
    clock_gettime(clock, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

double wg_cost_now(void) { return clock_ms(CLOCK_MONOTONIC); }
double wg_cost_busy(void) { return clock_ms(CLOCK_THREAD_CPUTIME_ID); }

#define FOLLOWS 0.1             /* how much of a new time goes into the usual one */

void wg_cost_add(wg_cost *c, int step, double ms) {
    c->usual[step] += (c->usual[step] > 0 ? FOLLOWS : 1) * (ms - c->usual[step]);
    c->ms[step] += ms;
    c->times[step]++;
}

void wg_cost_follow(wg_cost *c, double ms, double busy_ms, int places, int pixels) {
    wg_cost_add(c, WG_TRACK, ms);
    if (ms <= c->longest.ms) return;
    c->longest.ms = ms;
    c->longest.busy = busy_ms;
    c->longest.places = places;
    c->longest.pixels = pixels;
}

void wg_cost_search(wg_cost *c, double took_ms, double all_ms, double copy_ms, int markers, int torn) {
    wg_cost_add(c, WG_SEARCH, took_ms);
    wg_cost_add(c, WG_SEARCHED, all_ms);
    wg_cost_add(c, WG_COPY, copy_ms);
    c->found += markers > 0;
    c->torn += torn;
    c->torn_found += torn && markers > 0;
}

void wg_cost_marker(wg_cost *c, int again, int found) {
    if (!again) { c->wanted++; c->got = 0; }
    if (found && !c->got) { c->read++; c->got = 1; }
}

/* The cores' time so far, together: proc(5), /proc/stat's first line: user nice system idle iowait irq softirq */
static int cores(long long *idle, long long *all) {
    char path[TGC_PATH_MAX], text[512];
    long long t[7];
    if (tgc_read(tgc_path(path, sizeof path, "/proc/stat"), text, sizeof text) < 0) return -1;
    if (sscanf(text, "cpu %lld %lld %lld %lld %lld %lld %lld", t, t + 1, t + 2, t + 3, t + 4, t + 5, t + 6) != 7) return -1;
    *idle = t[3] + t[4];
    *all = t[0] + t[1] + t[2] + t[3] + t[4] + t[5] + t[6];
    return 0;
}

void wg_cost_tell(wg_cost *c, int gates) {
    int64_t now = tgc_mono_ms();
    double each[WG_STEPS], seconds = (double)(now - c->since) / 1e3;
    long long idle = 0, all = 0;
    char rest[32] = "";
    for (int i = 0; i < WG_STEPS; i++) each[i] = c->times[i] ? c->ms[i] / c->times[i] : 0;
    if (cores(&idle, &all) == 0 && c->all && all > c->all) snprintf(rest, sizeof rest, "; cores idle %.0f %%", 100.0 * (double)(idle - c->idle) / (double)(all - c->all));
    if (c->since) tgc_log('I', WG_APP, "%.1f pictures/s, %d gates, AprilTags read %d of %d; ms: look %.2f, track %.2f, at most %.0f (%.0f of work: %d places, %d thousand pixels), draw %.2f, show %.2f, in all %.2f, %.2f of work; search %.0f ms, %.1f/s, each done after %.0f ms, copied in %.0f ms, tags in %d of %d; rows of two pictures in %d, tags in %d%s",
                          c->pictures / (seconds > 0 ? seconds : 1), gates, c->read, c->wanted, each[WG_LOOK], each[WG_TRACK], c->longest.ms, c->longest.busy, c->longest.places, c->longest.pixels / 1000, each[WG_DRAW], each[WG_SHOW], each[WG_WHOLE], each[WG_WORK], each[WG_SEARCH],
                          c->times[WG_SEARCH] / (seconds > 0 ? seconds : 1), each[WG_SEARCHED], each[WG_COPY], c->found, c->times[WG_SEARCH], c->torn, c->torn_found, rest);
    wg_cost next = { .since = now, .idle = idle, .all = all };
    memcpy(next.usual, c->usual, sizeof next.usual);
    *c = next;
}

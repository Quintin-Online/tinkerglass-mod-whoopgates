// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/cost.h"

#include <stdio.h>
#include <string.h>

#include "app.h"
#include "fly/run/clock.h"
#include "see/picture/panel.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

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

/* The time first, and last in wg_cost_end: it holds all that is counted as work or waiting. */
wg_round wg_cost_begin(void) {
    const double ms = wg_clock_now(), busy = wg_clock_busy(), waited = wg_clock_waited();
    return (wg_round){ ms, busy, waited };
}

void wg_cost_with_gate(wg_cost *c, const wg_round *took) {
    c->gate.pictures++;
    c->gate.late += took->ms > WG_FIELD_MS;
    c->gate.ms += took->ms;
    c->gate.busy += took->busy;
    if (took->waited < 0) return;
    c->gate.known++;
    c->gate.waited += took->waited;
}

void wg_cost_end(wg_cost *c, const wg_round *began, int gates) {
    const double waited = wg_clock_waited(), busy = wg_clock_busy(), ms = wg_clock_now();
    const wg_round took = { ms - began->ms, busy - began->busy, began->waited < 0 ? -1 : waited - began->waited };
    wg_cost_add(c, WG_WHOLE, took.ms);
    wg_cost_add(c, WG_WORK, took.busy);
    if (gates) wg_cost_with_gate(c, &took);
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

/* The cores' time so far, together: proc(5), /proc/stat's first line: user nice system idle iowait irq softirq. They stay when it cannot be read. */
static void cores(long long *idle, long long *all) {
    char path[TGC_PATH_MAX], text[512];
    long long t[7];
    if (tgc_read(tgc_path(path, sizeof path, "/proc/stat"), text, sizeof text) < 0) return;
    if (sscanf(text, "cpu %lld %lld %lld %lld %lld %lld %lld", t, t + 1, t + 2, t + 3, t + 4, t + 5, t + 6) != 7) return;
    *idle = t[3] + t[4];
    *all = t[0] + t[1] + t[2] + t[3] + t[4] + t[5] + t[6];
}

static double each(const wg_cost *c, int step) { return c->times[step] ? c->ms[step] / c->times[step] : 0; }

/* How much of the cores' time nothing used since the last line, or nothing when it is not known. */
static void tell_idle(const wg_cost *c, long long idle, long long all, char *out, size_t n) {
    out[0] = 0;
    if (c->all && all > c->all) snprintf(out, n, "; cores idle %.0f %%", 100.0 * (double)(idle - c->idle) / (double)(all - c->all));
}

/* How long this thread waited for a core since the last line, also between pictures, or nothing when it is not known. */
static void tell_waited(const wg_cost *c, double waited, double seconds, char *out, size_t n) {
    out[0] = 0;
    if (c->waited >= 0 && waited >= 0) snprintf(out, n, "; waited for a core %.1f ms/s", (waited - c->waited) / seconds);
}

static void tell_search(const wg_cost *c, double seconds, char *out, size_t n) {
    snprintf(out, n, "search %.0f ms, %.1f/s, each done after %.0f ms, copied in %.0f ms, tags in %d of %d; rows of two pictures in %d, tags in %d",
             each(c, WG_SEARCH), c->times[WG_SEARCH] / seconds, each(c, WG_SEARCHED), each(c, WG_COPY), c->found, c->times[WG_SEARCH], c->torn, c->torn_found);
}

static void tell_steps(const wg_cost *c, int gates, double seconds, const char *search, const char *idle, const char *waited) {
    tgc_log('I', WG_APP, "%.1f pictures/s, %d gates, AprilTags read %d of %d; ms: look %.2f, track %.2f, at most %.0f (%.0f of work: %d places, %d thousand pixels), draw %.2f, show %.2f, in all %.2f, %.2f of work; %s%s%s",
            c->pictures / seconds, gates, c->read, c->wanted, each(c, WG_LOOK), each(c, WG_TRACK), c->longest.ms, c->longest.busy, c->longest.places, c->longest.pixels / 1000,
            each(c, WG_DRAW), each(c, WG_SHOW), each(c, WG_WHOLE), each(c, WG_WORK), search, idle, waited);
}

/* A line of its own: the log cuts a line at TG_LIMIT_LOG_LINE. */
static void tell_gate(const wg_cost *c, double seconds) {
    char waited[48] = "";
    const int k = c->gate.pictures;
    if (!k) return;
    if (c->gate.known) snprintf(waited, sizeof waited, " %.2f waiting for a core,", c->gate.waited / c->gate.known);
    tgc_log('I', WG_APP, "with a gate: %.1f pictures/s of %.2f ms, %.2f of work,%s %d longer than %d ms", k / seconds, c->gate.ms / k, c->gate.busy / k, waited, c->gate.late, WG_FIELD_MS);
}

int wg_cost_due(const wg_cost *c, int64_t now, int debug) { return now - c->since >= (debug ? TG_FLY_DEBUG_LOG_MS : TG_FLY_LOG_MS); }

void wg_cost_tell(wg_cost *c, int gates, int debug) {
    const int64_t now = tgc_mono_ms();
    const double seconds = now > c->since ? (double)(now - c->since) / 1e3 : 1;
    wg_cost next = { .since = now, .waited = wg_clock_waited() };
    cores(&next.idle, &next.all);
    if (c->since) {
        char search[200], idle[32], waited[48];
        tell_search(c, seconds, search, sizeof search);
        tell_idle(c, next.idle, next.all, idle, sizeof idle);
        tell_waited(c, next.waited, seconds, waited, sizeof waited);
        tell_steps(c, gates, seconds, search, idle, waited);
        if (debug) tell_gate(c, seconds);
    }
    memcpy(next.usual, c->usual, sizeof next.usual);
    *c = next;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/cost.h"

#include <limits.h>
#include <string.h>
#include <sys/resource.h>

#include "fly/run/clock.h"
#include "log/log.h"
#include "log/long_line.h"
#include "text/number.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define LONG_MS 17              /* a picture that takes longer is not done when the next one comes: NTSC's are 16.7 ms apart */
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

/* Asked for each picture only with the setting Debug log: it is a file to read. */
static double waited_so_far(const wg_cost *c) { return c->debug ? wg_clock_waited() : -1; }

/* The time first, and last in wg_cost_end: it holds all that is counted as work or waiting. */
wg_round wg_cost_begin(const wg_cost *c) {
    const double ms = wg_clock_now(), busy = wg_clock_busy(), waited = waited_so_far(c);
    return (wg_round){ ms, busy, waited };
}

double wg_cost_mark(const wg_cost *c) { return c->debug ? wg_clock_busy() : 0; }

double wg_cost_part(wg_cost *c, int part, double from) {
    const double now = wg_cost_mark(c);
    c->part[part] += now - from;
    return now;
}

double wg_cost_turn(wg_cost *c, int known, double from) {
    c->unturned += !known;
    return wg_cost_part(c, WG_TURN, from);
}

void wg_cost_with_gate(wg_cost *c, const wg_round *took) {
    c->gate.pictures++;
    c->gate.late += took->ms > LONG_MS;
    c->gate.ms += took->ms;
    c->gate.busy += took->busy;
    for (int i = 0; i < WG_PARTS; i++) c->gate.part[i] += c->part[i];
    if (took->waited < 0) return;
    c->gate.known++;
    c->gate.waited += took->waited;
}

void wg_cost_end(wg_cost *c, const wg_round *began, int gates) {
    const double waited = waited_so_far(c), busy = wg_clock_busy(), ms = wg_clock_now();
    const wg_round took = { ms - began->ms, busy - began->busy, began->waited < 0 ? -1 : waited - began->waited };
    wg_cost_add(c, WG_WHOLE, took.ms);
    wg_cost_add(c, WG_WORK, took.busy);
    if (gates) wg_cost_with_gate(c, &took);
    memset(c->part, 0, sizeof c->part);
}

void wg_cost_search(wg_cost *c, int size, double took_ms, double all_ms, double copy_ms, int markers, int torn) {
    c->search[size].n++;
    c->search[size].found += markers > 0;
    c->search[size].took += took_ms;
    c->search[size].all += all_ms;
    c->search[size].copy += copy_ms;
    c->torn += torn;
    c->torn_found += torn && markers > 0;
}

void wg_cost_marker(wg_cost *c, int again, int found) {
    if (!again) { c->wanted++; c->got = 0; }
    if (found && !c->got) { c->read++; c->got = 1; }
}

#define CORES "cpu "            /* what that line begins with */

/* The cores' time so far, together: proc(5), /proc/stat's first line: user nice system idle iowait irq softirq. They stay when it cannot be read. */
static void cores(long long *idle, long long *all) {
    char path[TGC_PATH_MAX], text[512];
    long long t[7];
    if (tgc_read(tgc_path(path, sizeof path, "/proc/stat"), text, sizeof text) < 0) return;
    const char *at = text + strlen(CORES);
    if (strncmp(text, CORES, strlen(CORES)) != 0) return;
    for (int i = 0; i < 7; i++) if (wg_number(&at, 0, LLONG_MAX, &t[i]) < 0) return;
    *idle = t[3] + t[4];
    *all = t[0] + t[1] + t[2] + t[3] + t[4] + t[5] + t[6];
}

static double each(const wg_cost *c, int step) { return c->times[step] ? c->ms[step] / c->times[step] : 0; }

/* How much of the cores' time nothing used since the last line, or nothing when it is not known. */
static void tell_idle(const wg_cost *c, long long idle, long long all, wg_long_line *l) {
    if (c->all && all > c->all) wg_long_line_add(l, "; cores idle %.0f %%", 100.0 * (double)(idle - c->idle) / (double)(all - c->all));
}

/* How long this thread waited for a core since the last line, also between pictures, or nothing when it is not known. */
static void tell_waited(const wg_cost *c, double waited, double seconds, wg_long_line *l) {
    if (c->waited >= 0 && waited >= 0) wg_long_line_add(l, "; waited for a core %.1f ms/s", (waited - c->waited) / seconds);
}

static void tell_size(const wg_cost *c, int size, double seconds, wg_long_line *l) {
    const int k = c->search[size].n, some = k ? k : 1;
    wg_long_line_add(l, "%.1f/s of %.0f ms, done after %.0f, copied in %.0f, tags in %d of %d", k / seconds, c->search[size].took / some, c->search[size].all / some, c->search[size].copy / some, c->search[size].found, k);
}

static void tell_search(const wg_cost *c, double seconds) {
    wg_long_line l = { 0 };
    wg_long_line_add(&l, "searches at full size: ");
    tell_size(c, WG_FULL, seconds, &l);
    wg_long_line_add(&l, ", rows of two pictures in %d, of these with tags %d; at half: ", c->torn, c->torn_found);
    tell_size(c, WG_HALF, seconds, &l);
    wg_log_info("%s", l.text);
}

/* now: the counts of now. */
static void tell_steps(const wg_cost *c, const wg_cost *now, int gates, double seconds) {
    wg_long_line l = { 0 };
    wg_long_line_add(&l, "%.1f pictures/s, %d gates, AprilTags read %d of %d; ms: look %.2f, track %.2f, at most %.0f (%.0f of work: %d places, %d thousand pixels), draw %.2f, show %.2f, in all %.2f, %.2f of work",
            c->pictures / seconds, gates, c->read, c->wanted, each(c, WG_LOOK), each(c, WG_TRACK), c->longest.ms, c->longest.busy, c->longest.places, c->longest.pixels / 1000,
            each(c, WG_DRAW), each(c, WG_SHOW), each(c, WG_WHOLE), each(c, WG_WORK));
    tell_idle(c, now->idle, now->all, &l);
    tell_waited(c, now->waited, seconds, &l);
    wg_log_info("%s", l.text);
}

/* A line of its own: the log cuts a line at TG_LIMIT_LOG_LINE. */
static void tell_gate(const wg_cost *c, double seconds) {
    wg_long_line l = { 0 };
    const int k = c->gate.pictures;
    if (!k) return;
    wg_long_line_add(&l, "with a gate: %.1f pictures/s of %.2f ms, %.2f of work,", k / seconds, c->gate.ms / k, c->gate.busy / k);
    if (c->gate.known) wg_long_line_add(&l, " %.2f waiting for a core,", c->gate.waited / c->gate.known);
    wg_long_line_add(&l, " %d longer than %d ms", c->gate.late, LONG_MS);
    wg_log_info("%s", l.text);
}

int wg_cost_due(const wg_cost *c, int64_t now) { return now - c->since >= (c->debug ? TG_FLY_DEBUG_LOG_MS : TG_FLY_LOG_MS); }

/* How often this program's memory had to be fetched so far (getrusage(2)): minor and major faults. */
static void fetches(wg_cost *c) {
    struct rusage used = { 0 };
    getrusage(RUSAGE_SELF, &used);
    c->stored = used.ru_majflt;
    c->fetched = used.ru_minflt + used.ru_majflt;
}

/* What the work on them went into, and how often memory had to be fetched since the last line; now: the counts of now. */
static void tell_parts(const wg_cost *c, const wg_cost *now) {
    static const char *const NAMES[WG_PARTS] = { [WG_TURN] = "turn", [WG_COPY_IN] = "copy in", [WG_READ] = "read", [WG_HOLD] = "hold", [WG_WIPE] = "wipe", [WG_TUBES] = "tubes", [WG_COPY_OUT] = "copy out", [WG_PUSH] = "push" };
    wg_long_line l = { 0 };
    if (!c->gate.pictures) return;
    wg_long_line_add(&l, "with a gate, ms of work: ");
    for (int i = 0; i < WG_PARTS; i++) wg_long_line_add(&l, "%s%s %.2f", i ? ", " : "", NAMES[i], c->gate.part[i] / c->gate.pictures);
    wg_long_line_add(&l, "; memory fetched %ld times, %ld of them from storage", now->fetched - c->fetched, now->stored - c->stored);
    wg_log_info("%s", l.text);
}

void wg_cost_tell(wg_cost *c, int gates) {
    const int64_t now = tgc_mono_ms();
    const double seconds = now > c->since ? (double)(now - c->since) / 1e3 : 1;
    wg_cost next = { .debug = c->debug, .since = now, .waited = wg_clock_waited() };
    cores(&next.idle, &next.all);
    fetches(&next);
    if (c->since) {
        tell_steps(c, &next, gates, seconds);
        tell_search(c, seconds);
        if (c->debug) {
            tell_gate(c, seconds);
            tell_parts(c, &next);
            if (c->pictures) wg_log_info("the camera's turn was not known in %d of %d pictures", c->unturned, c->pictures);
        }
    }
    memcpy(next.usual, c->usual, sizeof next.usual);
    *c = next;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/told.h"

#include <math.h>

#include "text/write.h"

#define LONGEST 599999.0        /* hundredths of a second: 99:59.99 */

void wg_tell(wg_told *t, const char *label, int tone) {
    wg_write(t->label, sizeof t->label, "%s", label);
    t->tone = tone;
}

void wg_tell_count(wg_told *t, const char *label, int count, int tone) {
    wg_tell(t, label, tone);
    wg_write(t->value, sizeof t->value, "%d", count);
}

void wg_tell_gates(wg_told *t, const char *label, int gates, int tone) {
    wg_tell(t, label, tone);
    wg_write(t->value, sizeof t->value, "%d GATE%s", gates, gates == 1 ? "" : "S");
}

static unsigned whole(double hundredths) { return (unsigned)fmin(fmax(hundredths, 0), LONGEST); }

static void write_seconds(wg_told *t, unsigned all) { wg_write(t->value, sizeof t->value, "%u.%02u", all / 100, all % 100); }

/* hundredths of a second; minutes only when there are any */
static void write_time(wg_told *t, double hundredths) {
    const unsigned all = whole(hundredths), min = all / 6000 % 100;
    if (min) wg_write(t->value, sizeof t->value, "%u:%02u.%02u", min, all / 100 % 60, all % 100);
    else write_seconds(t, all);
}

void wg_tell_time(wg_told *t, const char *label, double ms, int tone) {
    if (ms <= 0) return;
    wg_tell(t, label, tone);
    write_time(t, round(ms / 10));
}

void wg_tell_clock(wg_told *t, const char *label, double hundredths) {
    wg_tell(t, label, WG_PLAIN);
    write_time(t, hundredths);
}

void wg_tell_seconds(wg_told *t, const char *label, double hundredths, int tone) {
    wg_tell(t, label, tone);
    write_seconds(t, whole(hundredths));
}

int wg_told_yet(int64_t since, int64_t ms, int64_t so_long) { return ms - since < so_long; }

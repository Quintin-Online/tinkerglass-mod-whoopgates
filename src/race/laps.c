// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps.h"

static int gate(wg_laps *l, const wg_route *r, int place) {
    l->next = (place + 1) % r->n;
    l->doubt = 0;
    return WG_LAP_GATE;
}

static int start(wg_laps *l, const wg_route *r, const wg_pass *p, int said) {
    gate(l, r, 0);
    l->running = 1;
    l->started = *p;
    return said;
}

/* Every gate up to the first one again was flown, or may have been. */
static int all_flown(const wg_laps *l, const wg_route *r) { return l->next == 0 || (l->doubt && l->next == r->n - 1); }

static int first_gate(wg_laps *l, const wg_route *r, const wg_pass *p) {
    if (!l->running) return start(l, r, p, WG_LAP_STARTED);
    if (!all_flown(l, r)) {
        wg_times_break(&l->times);
        return start(l, r, p, WG_LAP_AGAIN);
    }
    const int sure = p->verdict == WG_THROUGH && l->started.verdict == WG_THROUGH;
    wg_times_add(&l->times, p->ms - l->started.ms, sure);
    return start(l, r, p, WG_LAP_DONE);
}

/* The first gate may have been flown, and now the one after it was: so it counts, at its own time. */
static int first_after_all(wg_laps *l, const wg_route *r) {
    const wg_pass first = l->maybe;
    const int said = first_gate(l, r, &first);
    gate(l, r, 1);
    return said;
}

/* The next gate, or the one after it when the next one may have been flown. */
static int in_turn(const wg_laps *l, int place) { return place == l->next || (l->doubt && l->next && place == l->next + 1); }

/* After the last gate comes the first one: then any but the last are ahead of their turn. */
static int too_early(const wg_laps *l, const wg_route *r, int place) { return l->next ? place > l->next : place < r->n - 1; }

static int through(wg_laps *l, const wg_route *r, const wg_pass *p, int place) {
    if (place == 0) return first_gate(l, r, p);
    if (!l->running || place < 0) return WG_LAP_NOTHING;
    if (l->doubt && !l->next && place == 1) return first_after_all(l, r);
    if (in_turn(l, place)) return gate(l, r, place);
    return too_early(l, r, place) ? WG_LAP_MISSED : WG_LAP_NOTHING;
}

static int may_be(wg_laps *l, const wg_pass *p) {
    l->doubt = 1;
    l->maybe = *p;
    return WG_LAP_NOTHING;
}

int wg_laps_pass(wg_laps *l, const wg_route *r, const wg_pass *p) {
    const int place = wg_route_find(r, p->number), due = l->running && place == l->next;
    switch (p->verdict) {
    case WG_THROUGH: return through(l, r, p, place);
    case WG_PAST: return due && !l->doubt ? WG_LAP_MISSED : WG_LAP_NOTHING;
    default: return due ? may_be(l, p) : WG_LAP_NOTHING;
    }
}

int wg_laps_trust(wg_laps *l, const wg_route *r, const wg_pass *p) {
    const int ends = l->running && p->verdict == WG_UNSURE && wg_route_find(r, p->number) == 0 && all_flown(l, r);
    return ends ? first_gate(l, r, p) : WG_LAP_NOTHING;
}

void wg_laps_stop(wg_laps *l) {
    l->running = 0;
    wg_times_break(&l->times);
}

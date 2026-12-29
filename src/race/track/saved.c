// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/track/saved.h"

#include "store/numbers_file.h"

/* Each number one of a gate's markers, and once. */
static int is_track(const wg_route *r) {
    for (int i = 0; i < r->n; i++) if (r->number[i] < 1 || r->number[i] > TG_GATE_MAX || wg_route_find(r, r->number[i]) != i) return 0;
    return 1;
}

int wg_route_load(const char *folder, wg_route *out) {
    const int n = wg_store_load(folder, TG_STORE_TRACK, out->number, TG_GATE_MAX);
    out->n = n > 0 ? n : 0;
    if (n >= 0 && is_track(out)) return n > 0;
    out->n = 0;
    return -1;
}

int wg_route_save(const char *folder, const wg_route *r) { return wg_store_save(folder, TG_STORE_TRACK, r->number, r->n); }

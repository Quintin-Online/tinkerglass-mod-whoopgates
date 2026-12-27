// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/trail.h"

#include <stddef.h>

void wg_trail_add(wg_trail *t, const wg_sight *s) { t->sight[t->n++ % WG_TRAIL] = *s; }

const wg_sight *wg_trail_back(const wg_trail *t, int before) {
    return before < 0 || before >= WG_TRAIL || before >= t->n ? NULL : &t->sight[(t->n - 1 - before) % WG_TRAIL];
}

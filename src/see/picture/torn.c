// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/picture/torn.h"

#include <string.h>

int wg_torn_rows(wg_panel *p, const wg_video *v, uint8_t *to) {
    for (int i = 0; i < WG_TORN_ROWS(v->h); i++)
        if (wg_panel_copy(p, v, 0, i * WG_TORN_EVERY, v->w, 1, to + (size_t)i * (size_t)v->w, v->w) < 0) return -1;
    return 0;
}

int wg_torn(const uint8_t *before, const uint8_t *copy, const uint8_t *after, int w, int rows) {
    const size_t n = (size_t)w;
    int old = 0, new = 0;
    for (int i = 0; i < WG_TORN_ROWS(rows); i++) {
        const uint8_t *b = before + (size_t)i * n, *c = copy + (size_t)i * WG_TORN_EVERY * n, *a = after + (size_t)i * n;
        if (!memcmp(b, a, n)) continue;
        old |= !memcmp(c, b, n);
        new |= !memcmp(c, a, n);
    }
    return old && new;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/track/route.h"

int wg_route_find(const wg_route *r, int number) {
    for (int i = 0; i < r->n; i++) if (r->number[i] == number) return i;
    return -1;
}

int wg_route_learn(wg_route *r, int number) {
    const int place = wg_route_find(r, number);
    if (place < 0) r->number[r->n++] = number;
    return place == 0;
}

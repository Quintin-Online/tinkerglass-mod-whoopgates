// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/laps/results.h"

static int place_of(int race) { return (race - 1) % WG_RESULTS; }

void wg_results_add(wg_results *r, wg_result is) {
    r->flown++;
    r->kept[place_of(r->flown)] = is;
}

int wg_results_first(int last, int most) { return last > most ? last - most + 1 : 1; }

const wg_result *wg_results_of(const wg_results *r, int race) { return &r->kept[place_of(race)]; }

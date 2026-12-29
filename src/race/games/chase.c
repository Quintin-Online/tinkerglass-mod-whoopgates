// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/chase.h"

/* The next number by chance: POSIX.1-2017, rand(), its example. Below 32768, enough for a track. */
static int chance(wg_chase *c, int below) {
    c->luck = c->luck * 1103515245u + 12345u;
    return (int)(c->luck / 65536 % 32768) % below;
}

static int other_than(wg_chase *c, int place) { return c->gates > 1 ? (place + 1 + chance(c, c->gates - 1)) % c->gates : 0; }

void wg_chase_begin(wg_chase *c, int gates, unsigned luck) {
    *c = (wg_chase){ .gates = gates, .luck = luck };
    if (gates < 1) return;
    c->now = chance(c, gates);
    c->then = other_than(c, c->now);
}

int wg_chase_wants(const wg_chase *c, int place) { return !c->gates || place == c->now; }

void wg_chase_next(wg_chase *c) {
    c->now = c->then;
    c->then = other_than(c, c->now);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/game.h"

#include <limits.h>
#include <string.h>

#include "text/number.h"

static const char *const names[WG_GAMES] = { [WG_NO_GAME] = "Off", [WG_RACE] = "Race", [WG_TIME_ATTACK] = "Time Attack", [WG_CHASE] = "Chase the Gates" };

wg_game wg_game_of(const char *name, const char *laps, const char *time) {
    wg_game is = { WG_NO_GAME, 0, 0 };
    if (!strcmp(name, "Practice")) return (wg_game){ WG_RACE, 0, 0 };
    for (int kind = 0; kind < WG_GAMES; kind++) if (!strcmp(name, names[kind])) is.kind = kind;
    if (!is.kind) return is;
    long long n;
    const int timed = wg_game_timed(&is);
    if (wg_number(timed ? &time : &laps, 1, INT_MAX, &n) < 0) return (wg_game){ WG_NO_GAME, 0, 0 };
    if (timed) is.ms = n * 1000;
    else is.laps = (int)n;
    return is;
}

int wg_game_timed(const wg_game *g) { return g->kind > WG_RACE; }

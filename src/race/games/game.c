// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/game.h"

#include <stdlib.h>
#include <string.h>

static const char *const names[WG_GAMES] = { [WG_NO_GAME] = "Off", [WG_RACE] = "Race", [WG_TIME_ATTACK] = "Time Attack", [WG_CHASE] = "Chase the Gates" };

wg_game wg_game_of(const char *name, const char *laps) {
    wg_game is = { WG_NO_GAME, 0 };
    if (!strcmp(name, "Practice")) return (wg_game){ WG_RACE, 0 };
    for (int kind = 0; kind < WG_GAMES; kind++) if (!strcmp(name, names[kind])) is.kind = kind;
    if (is.kind == WG_RACE) is.laps = atoi(laps);
    return is.kind == WG_RACE && is.laps <= 0 ? (wg_game){ WG_NO_GAME, 0 } : is;
}

int wg_game_timed(const wg_game *g) { return g->kind > WG_RACE; }

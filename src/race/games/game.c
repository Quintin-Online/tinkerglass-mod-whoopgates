// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/game.h"

#include <stdlib.h>
#include <string.h>

wg_game wg_game_of(const char *name, const char *laps) {
    const int goal = strcmp(name, "Race") ? 0 : atoi(laps);
    if (goal > 0) return (wg_game){ WG_RACE, goal };
    return (wg_game){ strcmp(name, "Practice") ? WG_NO_GAME : WG_RACE, 0 };
}

/*
 * scene.h — what is told of a game against the clock while it is flown.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SCENE_H
#define WHOOPGATES_SCENE_H

#include "race/board.h"
#include "race/games/play.h"

/* kind: of the game (game.h); record: its most gates so far. As it stands at ms: in the places of a race's lap, last and best one */
void wg_scene_make(const wg_play *p, int kind, int record, int64_t ms, wg_board *out);

#endif

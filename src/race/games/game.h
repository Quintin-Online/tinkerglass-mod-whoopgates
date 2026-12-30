/*
 * game.h — what the settings Game, Laps and Time say (mod.json, config).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GAME_H
#define WHOOPGATES_GAME_H

#include <stdint.h>

/* laps: of a race, 0: it has no end, as Practice; ms: how long a game against the clock takes */
enum { WG_NO_GAME, WG_RACE, WG_TIME_ATTACK, WG_CHASE, WG_GAMES };
typedef struct { int kind, laps; int64_t ms; } wg_game;

/* Against the clock: it is counted down to, and has a record. */
int wg_game_timed(const wg_game *g);

/* name, laps, time: what is chosen in Game, in Laps, which only a race has, and in Time, seconds, which only a game against the clock has. Not known: no game */
wg_game wg_game_of(const char *name, const char *laps, const char *time);

#endif

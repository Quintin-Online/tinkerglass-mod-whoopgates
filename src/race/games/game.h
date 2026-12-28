/*
 * game.h — what the settings Game and Laps say (mod.json, config).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_GAME_H
#define WHOOPGATES_GAME_H

/* laps: of a race, 0: it has no end, as Practice */
enum { WG_NO_GAME, WG_RACE, WG_TIME_ATTACK, WG_CHASE, WG_GAMES };
typedef struct { int kind, laps; } wg_game;

/* Against the clock: it is counted down to, and has a record. */
int wg_game_timed(const wg_game *g);

/* name, laps: what is chosen in Game and in Laps, which only a race has. Neither known: no game */
wg_game wg_game_of(const char *name, const char *laps);

#endif

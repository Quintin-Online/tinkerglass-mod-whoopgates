/*
 * records.h — the most gates ever flown in each game against the clock: one file in the mod's data folder.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_RECORDS_H
#define WHOOPGATES_RECORDS_H

#include "race/games/game.h"

/* gates: of each kind of game, 0: none yet */
typedef struct { int gates[WG_GAMES]; } wg_records;

/* 1; 0 when none is saved; -1 when the file cannot be read as records: then there are none. */
int wg_records_load(const char *folder, wg_records *out);
int wg_records_save(const char *folder, const wg_records *r);   /* 0, or -1. It waits for the storage: not while gates are followed */

#endif

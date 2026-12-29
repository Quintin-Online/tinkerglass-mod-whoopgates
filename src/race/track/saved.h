/*
 * saved.h — the saved race track: one file in the mod's data folder.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SAVED_H
#define WHOOPGATES_SAVED_H

#include "race/track/route.h"

/* 1; 0 when none is saved; -1 when the file cannot be read as one: then the track has no gates. */
int wg_route_load(const char *folder, wg_route *out);
int wg_route_save(const char *folder, const wg_route *r);      /* 0, or -1. It waits for the storage: not while gates are followed */

#endif

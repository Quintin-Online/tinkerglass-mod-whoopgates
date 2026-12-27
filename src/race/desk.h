/*
 * desk.h — a race's work with the storage, on a thread of its own as it takes long: the switches are looked at now and then, a learned track is saved.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_DESK_H
#define WHOOPGATES_DESK_H

#include "race/track/route.h"

/* The settings (mod.json, config). race: it is not Off; laps: how many a race has, 0: no end */
typedef struct { int learn, race, laps, numbers; } wg_switches;

typedef struct wg_desk wg_desk;

/* folder: the mod's data folder; saved: the track there is, or none; learn_first: called on the desk's thread when the race or the numbers are on, or go on, without a track: Learn track is on from then on.
 * NULL: no memory or thread */
wg_desk *wg_desk_open(const char *folder, wg_route *saved, void (*learn_first)(void));

/* The switches as they were seen last, or now as it is when that would have to be waited for. */
void wg_desk_switches(wg_desk *d, wg_switches *now);

/* The track was learned: it is saved, and Learn track switched off; it is told as off from now on. */
void wg_desk_learned(wg_desk *d, const wg_route *r);

/* Ends the thread, once what is to be saved is. */
void wg_desk_close(wg_desk *d);

#endif

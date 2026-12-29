/*
 * desk.h — a race's work with the storage, on a thread of its own as it takes long: the switches and the menu are looked at now and then, a learned track and the records are saved.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_DESK_H
#define WHOOPGATES_DESK_H

#include "draw/canvas.h"
#include "race/games/game.h"
#include "race/games/records.h"
#include "race/track/route.h"

/* The settings (mod.json, config), and whether the tinkerglass menu is open, and where (wg_menu_look). */
typedef struct { int learn, numbers, menu; wg_box menu_at; wg_game game; } wg_switches;

typedef struct wg_desk wg_desk;

/* folder: the mod's data folder; saved: the track there is, or none; records: those there are.
 * NULL: no memory or thread */
wg_desk *wg_desk_open(const char *folder, wg_route *saved, wg_records *records);

/* The switches as they were seen last, or now as it is when that would have to be waited for. */
void wg_desk_switches(wg_desk *d, wg_switches *now);

/* The track was learned: it is saved, and Learn track switched off; it is told as off from now on. */
void wg_desk_learned(wg_desk *d, const wg_route *r);

/* There is a new record, or they are gone: they are saved. */
void wg_desk_records(wg_desk *d, const wg_records *r);

/* Ends the thread, once what is to be saved is. */
void wg_desk_close(wg_desk *d);

#endif

/*
 * console.h — the way back to the tinkerglass console, which closes before it starts one of the mod's screens.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CONSOLE_H
#define WHOOPGATES_CONSOLE_H

/* Asks core.menu to open the console again; call it when the own screen has gone. */
void wg_console_open(void);

#endif

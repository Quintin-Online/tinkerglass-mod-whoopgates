/*
 * menu.h — whether the tinkerglass menu, or another of tinkerglass's windows, is on the screen.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_MENU_H
#define WHOOPGATES_MENU_H

/* There is one at a time, whichever program shows it. For a moment there is none between the menu and an app that it starts. */
int wg_menu_open(void);

#endif

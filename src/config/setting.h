/*
 * setting.h — the mod's settings that are on or off (mod.json, config), as the console and the web app save them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SETTING_H
#define WHOOPGATES_SETTING_H

int wg_setting(const char *key);

/* Some of them at once, at most WG_SETTINGS. */
#define WG_SETTINGS 8
void wg_settings(int n, const char *const keys[], int on[]);

int wg_setting_save(const char *key, int on);   /* 0, or -1. It waits for the storage */

#endif

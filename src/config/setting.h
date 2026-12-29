/*
 * setting.h — the mod's settings (mod.json, config), as the console and the web app save them.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_SETTING_H
#define WHOOPGATES_SETTING_H

#include "tgc.h"

typedef char wg_value[TGC_CFG_VALUE];

/* Some of them at once, at most WG_SETTINGS. Empty: they cannot be read */
#define WG_SETTINGS 8
void wg_settings(int n, const char *const keys[], wg_value out[]);

/* Whether one that is on or off is on. */
int wg_is_on(const wg_value v);
int wg_setting(const char *key);

int wg_setting_save(const char *key, int on);   /* 0, or -1. It waits for the storage */

#endif

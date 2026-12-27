// SPDX-License-Identifier: AGPL-3.0-or-later
#include "config/setting.h"

#include <string.h>

#include "app.h"
#include "tgc.h"

/* A bool is 1 or 0 (docs/mods.md, config). */
void wg_settings(int n, const char *const keys[], int on[]) {
    char text[WG_SETTINGS][TGC_CFG_VALUE], *out[WG_SETTINGS] = { 0 };
    for (int i = 0; i < n; i++) out[i] = text[i];
    const int read = tgc_cfg_get_many(WG_APP, n, keys, out, sizeof text[0]) == 0;
    for (int i = 0; i < n; i++) on[i] = read && !strcmp(text[i], "1");
}

int wg_setting(const char *key) {
    int on;
    wg_settings(1, &key, &on);
    return on;
}

int wg_setting_save(const char *key, int on) {
    return tgc_cfg_set(WG_APP, 1, &key, (const char *const[]){ on ? "1" : "0" }, NULL, NULL, 0);
}

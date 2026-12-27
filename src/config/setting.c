// SPDX-License-Identifier: AGPL-3.0-or-later
#include "config/setting.h"

#include <string.h>

#include "app.h"

void wg_settings(int n, const char *const keys[], wg_value out[]) {
    char *to[WG_SETTINGS] = { 0 };
    for (int i = 0; i < n; i++) to[i] = out[i];
    if (tgc_cfg_get_many(WG_APP, n, keys, to, sizeof *out) == 0) return;
    for (int i = 0; i < n; i++) out[i][0] = 0;
}

/* A bool is 1 or 0 (docs/mods.md, config). */
int wg_is_on(const wg_value v) { return !strcmp(v, "1"); }

int wg_setting(const char *key) {
    wg_value v;
    wg_settings(1, &key, &v);
    return wg_is_on(v);
}

int wg_setting_save(const char *key, int on) {
    return tgc_cfg_set(WG_APP, 1, &key, (const char *const[]){ on ? "1" : "0" }, NULL, NULL, 0);
}

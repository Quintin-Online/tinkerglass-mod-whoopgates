// Android's properties for the tests: files below $TG_ROOT/props, with init's one rule we use: DJI's AR service
// follows its switch, unless AR_STUCK is set. PROP_REFUSED: nothing can be set. PROP_HANGS: setting this value never ends. SPDX-License-Identifier: AGPL-3.0-or-later
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/system_properties.h>
#include <unistd.h>

static FILE *prop(const char *name, const char *mode) {
    char path[4096];
    snprintf(path, sizeof path, "%s/props/%s", getenv("TG_ROOT") ? getenv("TG_ROOT") : "", name);
    return fopen(path, mode);
}

int __system_property_get(const char *name, char *value) {
    FILE *f = prop(name, "r");
    size_t n = f ? fread(value, 1, PROP_VALUE_MAX - 1, f) : 0;
    if (f) fclose(f);
    value[n] = 0;
    return (int)n;
}

static int put(const char *name, const char *value) {
    FILE *f = prop(name, "w");
    return f && fputs(value, f) >= 0 && fclose(f) == 0 ? 0 : -1;
}

int __system_property_set(const char *name, const char *value) {
    if (getenv("PROP_REFUSED") && !strcmp(getenv("PROP_REFUSED"), value)) return -1;
    while (getenv("PROP_HANGS") && !strcmp(getenv("PROP_HANGS"), value)) sleep(1);
    if (put(name, value) < 0) return -1;
    FILE *f = getenv("HAL_CALLS") ? fopen(getenv("HAL_CALLS"), "a") : NULL;      /* beside the display library's calls */
    if (f) { fprintf(f, "ar %s\n", value); fclose(f); }
    if (!strcmp(name, "dji.arhome_service") && !getenv("AR_STUCK")) return put("init.svc.dji_arhome", strcmp(value, "0") ? "running" : "stopped");
    return 0;
}
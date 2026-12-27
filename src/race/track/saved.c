// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/track/saved.h"

#include <errno.h>
#include <stdio.h>

#include "tgc.h"

#define NUMBER_TEXT 12          /* a number and a blank */

/* Each number one of a gate's markers, and once. */
static int read_all(FILE *f, wg_route *r) {
    for (int number, got; (got = fscanf(f, "%9d", &number)) != EOF;) {
        if (got != 1 || number < 1 || number > TG_GATE_MAX || wg_route_find(r, number) >= 0) return -1;
        r->number[r->n++] = number;
    }
    return r->n ? 1 : -1;
}

int wg_route_load(const char *folder, wg_route *out) {
    char file[TGC_PATH_MAX];
    out->n = 0;
    FILE *f = fopen(tgc_join(file, sizeof file, folder, TG_STORE_TRACK), "re");
    if (!f) return errno == ENOENT ? 0 : -1;
    const int found = read_all(f, out);
    fclose(f);
    if (found < 0) out->n = 0;
    return found;
}

int wg_route_save(const char *folder, const wg_route *r) {
    char file[TGC_PATH_MAX], text[TG_GATE_MAX * NUMBER_TEXT] = "";
    int n = 0;
    for (int i = 0; i < r->n; i++) n += snprintf(text + n, sizeof text - (size_t)n, i ? " %d" : "%d", r->number[i]);
    snprintf(text + n, sizeof text - (size_t)n, "\n");
    return tgc_write_str(tgc_join(file, sizeof file, folder, TG_STORE_TRACK), text);
}

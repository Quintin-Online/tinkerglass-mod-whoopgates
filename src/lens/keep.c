// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/keep.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define NUMBERS 8               /* the picture's width and height, and the lens */
#define LINE 256                /* a name and the numbers, of 24 characters at most, %.17g */

static const char *const NAMES[] = { TG_STORE_LENS_DIGITAL, TG_STORE_LENS_ANALOG };
enum { NAMES_N = sizeof NAMES / sizeof *NAMES };

/* What follows the name. 1, or -1 when it is no lens. */
static int read_lens(const char *text, double size[2], wg_lens *out) {
    double v[NUMBERS];
    for (int i = 0; i < NUMBERS; i++) {
        char *end;
        v[i] = strtod(text, &end);
        if (end == text || !isfinite(v[i])) return -1;
        text = end;
    }
    if (strcmp(text, "\n") != 0 || !(v[0] > 0 && v[1] > 0 && v[2] > 0 && v[3] > 0)) return -1;
    size[0] = v[0];
    size[1] = v[1];
    *out = (wg_lens){ v[2], v[3], v[4], v[5], v[6], v[7] };
    return 1;
}

int wg_lens_load(const char *folder, const char *name, double size[2], wg_lens *out) {
    char file[TGC_PATH_MAX], line[LINE];
    const size_t n = strlen(name);
    int found = 0;
    FILE *f = fopen(tgc_join(file, sizeof file, folder, TG_STORE_LENS), "re");
    if (!f) return errno == ENOENT ? 0 : -1;
    while (!found && fgets(line, sizeof line, f))
        if (!strncmp(line, name, n) && line[n] == ' ') found = read_lens(line + n, size, out);
    if (ferror(f)) found = -1;
    (void)fclose(f);            /* only read */
    return found;
}

int wg_lens_save(const char *folder, const char *name, double w, double h, const wg_lens *l) {
    char file[TGC_PATH_MAX], text[NAMES_N * LINE] = "";
    int at = 0;
    for (int i = 0; i < NAMES_N; i++) {
        double size[2] = { w, h };
        wg_lens one = *l;
        if (strcmp(NAMES[i], name) != 0 && wg_lens_load(folder, NAMES[i], size, &one) <= 0) continue;
        at += snprintf(text + at, sizeof text - (size_t)at, "%s %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", NAMES[i], size[0], size[1], one.fx, one.fy, one.cx, one.cy, one.k1, one.k2);
    }
    return tgc_write_str(tgc_join(file, sizeof file, folder, TG_STORE_LENS), text);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/keep.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "tg_whoopgates_contract.h"
#include "tgc.h"

#define LINE 256                /* a name and eight numbers of 24 characters at most, %.17g */

static const char *const NAMES[] = { TG_STORE_LENS_DIGITAL, TG_STORE_LENS_ANALOG };
enum { NAMES_N = sizeof NAMES / sizeof *NAMES };

/* What follows the name. 1, or -1 when it is no lens. */
static int read_lens(const char *text, double size[2], wg_lens *out) {
    wg_lens l;
    char more[2];               /* something after them */
    const int n = sscanf(text, "%lf %lf %lf %lf %lf %lf %lf %lf %1s", &size[0], &size[1], &l.fx, &l.fy, &l.cx, &l.cy, &l.k1, &l.k2, more);
    if (n != 8 || !(size[0] > 0 && size[1] > 0 && l.fx > 0 && l.fy > 0) ||
        !isfinite(size[0] + size[1] + l.fx + l.fy + l.cx + l.cy + l.k1 + l.k2)) return -1;
    *out = l;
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
    fclose(f);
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

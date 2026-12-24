// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/keep.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>

#include "tg_whoopgates_contract.h"
#include "tgc.h"

int wg_lens_load(const char *folder, double size[2], wg_lens *out) {
    char file[TGC_PATH_MAX];
    wg_lens l;
    FILE *f = fopen(tgc_join(file, sizeof file, folder, TG_STORE_LENS), "re");
    if (!f) return errno == ENOENT ? 0 : -1;
    int n = fscanf(f, "%lf %lf %lf %lf %lf %lf %lf %lf", &size[0], &size[1], &l.fx, &l.fy, &l.cx, &l.cy, &l.k1, &l.k2);
    if (fscanf(f, " %*c") == EOF) n++;          /* and nothing after them */
    fclose(f);
    if (n != 9 || !(size[0] > 0 && size[1] > 0 && l.fx > 0 && l.fy > 0) ||
        !isfinite(size[0] + size[1] + l.fx + l.fy + l.cx + l.cy + l.k1 + l.k2)) return -1;
    *out = l;
    return 1;
}

int wg_lens_save(const char *folder, double w, double h, const wg_lens *l) {
    char file[TGC_PATH_MAX], text[256];
    snprintf(text, sizeof text, "%.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", w, h, l->fx, l->fy, l->cx, l->cy, l->k1, l->k2);
    return tgc_write_str(tgc_join(file, sizeof file, folder, TG_STORE_LENS), text);
}

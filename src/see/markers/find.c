// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/markers/find.h"

#include <stddef.h>

#include "napa_core.h"
#include "tg_whoopgates_contract.h"

/* Every pixel is looked at, for markers of this many and more a side. In ten recordings of the goggles (2026-12-09, tag36h11) 910 of the 939 markers were found that this or
 * AprilTag 3.4.5 reads, and 813 with 22 (napa_core.h: every other pixel), in half the time. */
#define SMALLEST 16
/* the rest as NAPA's own example has it (examples/c/detect_pgm.c). Up to three wrong cells of the 36 are put right, three only when they are beside each other or all were hard to tell (core/decode_quad.c): in seven recordings of the goggles
 * (2026-12-09 and 10, tag36h11), about 71,000 pictures, that reads 12 to 21 % more markers of an analog camera than with one, and never one that was not there. */
static const napa_params HOW = { .min_tag_px = SMALLEST, .max_hamming = 3, .min_contrast = 20, .min_border_cells = NAPA_DEFAULT_MIN_BORDER_CELLS, .sharpening_x100 = 25 };

wg_finder *wg_finder_open(int threads) {
    wg_finder *f = napa_create_family(TG_MARKER_FAMILY);
    if (f && napa_set_threads(f, threads) < 0) {
        napa_destroy(f);
        return NULL;
    }
    return f;
}

int wg_find(wg_finder *f, const uint8_t *picture, int w, int h, int stride, wg_mark *out, int max) {
    static const int at[4] = { 1, 0, 3, 2 };    /* NAPA's corners: bottom right, bottom left, top left, top right (examples/c/detect_pgm.c) */
    napa_detection found[max];
    /* the corners of a blurred marker put right (napa_core.h:136): without, one in an analog camera's picture is now and then read turned the other way (test/camera/follow.test.ts) */
    const int n = napa_detect_options(f, picture, w, h, stride, &HOW, found, max, 0, 0, NAPA_OPTION_ALIGN_CORNERS);
    for (int i = 0; i < n; i++) {
        out[i].number = found[i].id;
        for (int k = 0; k < 8; k++) out[i].corner[at[k / 2]][k % 2] = found[i].corners[k] + 0.5;        /* its 0, 0 is the middle of the first pixel */
    }
    return n < 0 ? 0 : n;       /* no memory: the next picture may be read again */
}

int wg_find_half(wg_finder *f, const uint8_t *half, int w, int h, wg_mark *out, int max) {
    const int n = wg_find(f, half, w, h, w, out, max);
    for (int i = 0; i < n; i++) for (int k = 0; k < 4; k++) {
        out[i].corner[k][0] *= 2;
        out[i].corner[k][1] = 2 * out[i].corner[k][1] - 0.5;            /* its rows are the upper ones of two */
    }
    return n;
}

void wg_finder_close(wg_finder *f) { napa_destroy(f); }

void wg_mark_corners(double x, double y, double side, double out[4][2]) {
    static const int at[4][2] = { { -1, 1 }, { 1, 1 }, { 1, -1 }, { -1, -1 } };
    for (int i = 0; i < 4; i++) {
        out[i][0] = x + at[i][0] * side / 2;
        out[i][1] = y + at[i][1] * side / 2;
    }
}

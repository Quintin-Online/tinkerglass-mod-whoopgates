/*
 * calibrate.h — the lens from pictures of the calibration page, and what to do for the next picture.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CALIBRATE_H
#define WHOOPGATES_CALIBRATE_H

#include "lens/lens.h"
#include "see/markers/find.h"
#include "tg_whoopgates_contract.h"

#define WG_PAGE_MARKS (TG_CALIBRATION_COLUMNS * TG_CALIBRATION_ROWS)
#define WG_PAGE_POINTS (WG_PAGE_MARKS * 4)
#define WG_PARTS (TG_CALIBRATION_PARTS_ACROSS * TG_CALIBRATION_PARTS_DOWN)
#define WG_ALL_PARTS ((1u << WG_PARTS) - 1)
#define WG_VIEWS 12             /* pictures at most */

/* The picture is divided into parts, left to right and down, a bit each in seen; the page is to be seen in all of them,
 * in any order. n: the pictures kept for that. */
typedef struct { int n; double on_page[WG_PAGE_POINTS][2], pixel[WG_PAGE_POINTS][2]; } wg_view;
typedef struct {
    int w, h, n;
    unsigned seen;
    int next;                   /* the part the page is to be moved to: the same one until it is seen. -1: none, or no page seen yet */
    int distance_pct;           /* CLOSER, FURTHER: the page belongs this far away, in parts of the distance it was seen at */
    int64_t last_ms;
    wg_view last, kept[WG_VIEWS];
} wg_calibration;

void wg_calibration_begin(wg_calibration *c, int w, int h);

/* What is to be done with the page, as the picture of that time shows it. TAKEN: its picture is kept. TILT: every part
 * has been seen, and a lens that is not told yet needs the page tilted another way. */
enum { WG_SHOW_PAGE, WG_CLOSER, WG_FURTHER, WG_LEFT, WG_RIGHT, WG_UP, WG_DOWN, WG_SLOWER, WG_TILT, WG_TAKEN };
int wg_calibration_see(wg_calibration *c, const wg_mark *marks, int n, int64_t ms);

/* How well a lens fits: how far the corners are from where they should be, pixels; the part of the focal length it can be
 * off by. -1: not known. */
typedef struct { double error, unsure; } wg_fitted;

/* The lens. 0, or -1 when the pictures do not tell it well enough, or not every part has been seen. */
int wg_calibration_lens(const wg_calibration *c, wg_lens *out, wg_fitted *how);

#endif

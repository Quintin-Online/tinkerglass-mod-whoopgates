/*
 * find.h — the markers in a picture.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_FIND_H
#define WHOOPGATES_FIND_H

#include <stdint.h>

/* corner: pixels; from the marker's bottom left one to the right, up and back */
typedef struct { int number; double corner[4][2]; } wg_mark;

typedef struct napa_detector wg_finder;
wg_finder *wg_finder_open(int threads);         /* NULL: no memory */
/* How many of the at most max. */
int wg_find(wg_finder *f, const uint8_t *picture, int w, int h, int stride, wg_mark *out, int max);
/* The same in the picture at half its size, for less than half the work: markers under 32 pixels a side are not found. w: its stride too; half: room for w / 2 x h / 2 */
int wg_find_half(wg_finder *f, const uint8_t *picture, int w, int h, uint8_t *half, wg_mark *out, int max);
void wg_finder_close(wg_finder *f);

/* the corners of a marker with its black square side mm wide and its middle at x, y, in the same order */
void wg_mark_corners(double x, double y, double side, double out[4][2]);

#endif

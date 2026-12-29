/*
 * cells.h — a picture in coarse cells: where each looks to through the lens, and how it moves when the camera turns.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_CELLS_H
#define WHOOPGATES_CELLS_H

#include "lens/lens.h"
#include "see/picture/small.h"

#define WG_CELL 2               /* so many numbers of a finer picture make a cell, each way */
#define WG_CELLS_W (WG_SMALL_W / WG_CELL)       /* at most: the finest ones are made of small.h's numbers */
#define WG_CELLS_H (WG_SMALL_H / WG_CELL)
#define WG_CELLS (WG_CELLS_W * WG_CELLS_H)
#define WG_CELLS_BEND 8         /* terms of the polynomial that stands for the lens */
#define WG_CELLS_WIDEST 1.75    /* radians from the middle: up to there it does */

/* x, y: from the lens's plane to a cell; bend: the lens, as a polynomial of a ray's z; ray: a cell's, length 1, z below -1: none; way: how far its place moves for each radian the camera turns round x, y and z */
typedef struct { int w, h; float x[2], y[2], bend[WG_CELLS_BEND], ray[WG_CELLS][3], way[WG_CELLS][3][2]; } wg_cells;

/* w x h of them, each so many pixels wide and high, from the picture's upper left corner on; lens: the picture's */
void wg_cells_begin(wg_cells *c, const wg_lens *lens, int w, int h, double pixels);

/* Whether the lens sees anything in a cell. */
static inline int wg_cells_seen(const wg_cells *c, int i) { return c->ray[i][2] >= -1; }

/* Where a ray of length 1 is among the cells; 0, 0: the middle of the first. */
static inline void wg_cells_place(const wg_cells *c, float a, float b, float z, float *x, float *y) {
    float f = c->bend[WG_CELLS_BEND - 1];
    for (int i = WG_CELLS_BEND - 2; i >= 0; i--) f = f * z + c->bend[i];
    *x = c->x[0] + c->x[1] * a * f;
    *y = c->y[0] + c->y[1] * b * f;
}

/* A number for each cell, WG_CELL x WG_CELL of a finer picture to one. to: w x h */
void wg_cells_coarser(const float *from, int from_w, float *to, int w, int h);

#endif

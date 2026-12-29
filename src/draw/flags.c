// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/flags.h"

#include <math.h>

#include "draw/font.h"

/* The right flag, in the font's units; the left one is its mirror image. */
#define POLE_FOOT 330.0         /* from the left end */
#define POLE_LEANS 290.0        /* so much further right at its top */
#define POLE_THICK 18.0
#define CLOTH_FROM 30.0         /* beside the pole */
#define CLOTH_TOP 640.0
#define CLOTH_HIGH 330.0
#define CLOTH_LONG 290.0
#define CLOTH_FALLS 120.0       /* so much at its end */
#define CLOTH_WAVE 45.0
#define COLUMNS 5
#define ROWS 4
#define BENDS 2                 /* a square's curved sides are so many straight pieces */

#define EDGE_POINTS (COLUMNS * BENDS + 1)
#define SQUARE (1 + 4 * (BENDS + 1))            /* numbers in an outline (font.h) */
#define POLE (1 + 8)
#define CLOTH (1 + 4 * EDGE_POINTS)

typedef struct { double x, y; } point;
typedef struct { int16_t *at; int n; } outline;

static double pole_at(double y) { return POLE_FOOT + POLE_LEANS * y / WG_FONT_CAP; }

/* along: from the pole on, down: from the top on, both 0 to 1 */
static point cloth_at(double along, double down) {
    const double y = CLOTH_TOP - CLOTH_HIGH * down;
    return (point){ pole_at(y) + CLOTH_FROM + CLOTH_LONG * along, y - CLOTH_FALLS * along + CLOTH_WAVE * sin(2 * M_PI * along) };
}

/* A closed line for both flags. The mirror image is written backwards: what is inside stays on the same side. */
static void add(outline *o, const point *p, int n) {
    for (int mirrored = 0; mirrored < 2; mirrored++) {
        o->at[o->n++] = (int16_t)n;
        for (int i = 0; i < n; i++) {
            const point q = p[mirrored ? n - 1 - i : i];
            o->at[o->n++] = (int16_t)lround(mirrored ? WG_FLAGS_WIDE - q.x : q.x);
            o->at[o->n++] = (int16_t)lround(q.y);
        }
    }
}

static void add_pole(outline *o) {
    const double foot = pole_at(0), top = pole_at(WG_FONT_CAP), half = POLE_THICK / 2;
    add(o, (point[]){ { top - half, WG_FONT_CAP }, { top + half, WG_FONT_CAP }, { foot + half, 0 }, { foot - half, 0 } }, 4);
}

/* Part of the cloth: some of its columns and rows, from one on. */
static void add_cloth(outline *o, int column, int columns, int row, int rows) {
    point p[2 * EDGE_POINTS];
    const int n = columns * BENDS + 1;
    for (int i = 0; i < n; i++) {
        const double along = (column + (double)i / BENDS) / COLUMNS;
        p[i] = cloth_at(along, (double)row / ROWS);
        p[2 * n - 1 - i] = cloth_at(along, (double)(row + rows) / ROWS);
    }
    add(o, p, 2 * n);
}

const int16_t *wg_flags_white(void) {
    static int16_t at[2 * (POLE + COLUMNS * ROWS / 2 * SQUARE) + 1];           /* it ends with a 0 */
    outline o = { at, 0 };
    if (at[0]) return at;
    add_pole(&o);
    for (int i = 0; i < COLUMNS * ROWS; i++) if ((i / COLUMNS + i % COLUMNS) % 2) add_cloth(&o, i % COLUMNS, 1, i / COLUMNS, 1);
    return at;
}

const int16_t *wg_flags_whole(void) {
    static int16_t at[2 * (POLE + CLOTH) + 1];
    outline o = { at, 0 };
    if (at[0]) return at;
    add_pole(&o);
    add_cloth(&o, 0, COLUMNS, 0, ROWS);
    return at;
}

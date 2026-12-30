// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/gates/preview.h"

#include <math.h>

#include "draw/neon.h"
#include "draw/shape.h"
#include "print/tag.h"

/* mm, white round the marker's black square: a cell and a half, as a tag needs one */
#define WHITE (TG_GATE_MARKER_MM * 1.5 / WG_TAG_CELLS)

/* Where the sheet is on the canvas: pixels a mm, and the marker's middle. */
typedef struct { double scale, x, y; } spot;

/* The canvas's pixels in a box of the sheet, mm from the marker's middle. */
static void box(const wg_canvas *c, const spot *at, double x0, double y0, double x1, double y1, uint32_t argb) {
    const int left = (int)lround(at->x + x0 * at->scale), right = (int)lround(at->x + x1 * at->scale);
    for (int y = (int)lround(at->y + y0 * at->scale); y < (int)lround(at->y + y1 * at->scale); y++)
        for (int x = left; x < right; x++) c->px[y * c->w + x] = argb;
}

static void sheet(const wg_canvas *c, const spot *at, int marker) {
    const double half = TG_GATE_MARKER_MM / 2.0, cell = (double)TG_GATE_MARKER_MM / WG_TAG_CELLS;
    box(c, at, -half - WHITE, -half - WHITE, half + WHITE, half + WHITE, 0xffffffff);
    for (int i = 0; i < WG_TAG_CELLS * WG_TAG_CELLS; i++) {
        const int column = i % WG_TAG_CELLS, row = i / WG_TAG_CELLS;
        const double x = column * cell - half, y = row * cell - half;
        if (wg_tag_black(marker, row, column)) box(c, at, x, y, x + cell, y + cell, 0xff000000);
    }
}

/* As large as the canvas is high for the marker and a gate like this one of any size, with its glow. */
static spot fit(const wg_canvas *c, wg_gate g) {
    double top = -TG_GATE_MARKER_MM / 2.0 - WHITE, bottom = -top;
    wg_shape s;
    for (g.pick[WG_SIZE] = 0; g.pick[WG_SIZE] < TG_GATE_SIZES_COUNT; g.pick[WG_SIZE]++) {
        wg_shape_make(&g, &s);
        for (int k = 0; k < s.n; k++) {
            top = fmin(top, s.at[k][1] - WG_GLOW * TG_GATE_TUBE_MM);
            bottom = fmax(bottom, s.at[k][1] + WG_GLOW * TG_GATE_TUBE_MM);
        }
    }
    const double scale = c->h / (bottom - top);
    return (spot){ scale, c->w / 2.0, -top * scale };
}

void wg_preview_draw(const wg_canvas *c, const wg_course *course, int i) {
    const wg_gate *g = &course->gate[i];
    const spot at = fit(c, *g);
    wg_shape s;
    wg_bead bead[WG_SHAPE_POINTS];
    wg_shape_make(g, &s);
    for (int k = 0; k < s.n; k++) bead[k] = (wg_bead){ at.x + s.at[k][0] * at.scale, at.y + s.at[k][1] * at.scale, TG_GATE_TUBE_MM * at.scale };
    wg_neon_tube(c, (wg_box){ 0, 0, c->w, c->h }, bead, s.n, s.closed, wg_gate_rgb(g));
    sheet(c, &at, wg_course_marker(course, i));
}

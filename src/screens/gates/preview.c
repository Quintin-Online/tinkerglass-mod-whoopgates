// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/gates/preview.h"

#include <math.h>

#include "fly/draw/shape.h"
#include "print/tag.h"

/* mm, white round the marker's black square: a cell and a half, as a tag needs one */
#define WHITE (TG_GATE_MARKER_MM * 1.5 / WG_TAG_CELLS)

/* The canvas's pixels in a box of the sheet, mm from the marker's middle. */
static void box(const wg_canvas *c, double scale, double x0, double y0, double x1, double y1, uint32_t argb) {
    const int left = (int)lround(c->w / 2.0 + x0 * scale), right = (int)lround(c->w / 2.0 + x1 * scale);
    for (int y = (int)lround(c->h / 2.0 + y0 * scale); y < (int)lround(c->h / 2.0 + y1 * scale); y++)
        for (int x = left; x < right; x++) c->px[y * c->w + x] = argb;
}

static void sheet(const wg_canvas *c, double scale, int marker) {
    const double half = TG_GATE_MARKER_MM / 2.0, cell = (double)TG_GATE_MARKER_MM / WG_TAG_CELLS;
    box(c, scale, -half - WHITE, -half - WHITE, half + WHITE, half + WHITE, 0xffffffff);
    for (int i = 0; i < WG_TAG_CELLS * WG_TAG_CELLS; i++) {
        const double x = i % WG_TAG_CELLS * cell - half, y = i / WG_TAG_CELLS * cell - half;
        if (wg_tag_black(marker, i / WG_TAG_CELLS, i % WG_TAG_CELLS)) box(c, scale, x, y, x + cell, y + cell, 0xff000000);
    }
}

void wg_preview_draw(const wg_canvas *c, const wg_course *course, int i) {
    static const double opening[] = TG_GATE_OPENINGS_MM;
    const wg_gate *g = &course->gate[i];
    double largest = 0;
    for (int k = 0; k < TG_GATE_OPENINGS_MM_COUNT; k++) largest = fmax(largest, opening[k]);
    const double scale = c->h / (largest + 2 * (1 + WG_GLOW) * TG_GATE_TUBE_MM);
    wg_shape s;
    wg_bead bead[WG_SHAPE_POINTS];
    wg_shape_make(g, &s);
    for (int k = 0; k < s.n; k++) bead[k] = (wg_bead){ c->w / 2.0 + s.at[k][0] * scale, c->h / 2.0 + s.at[k][1] * scale, TG_GATE_TUBE_MM * scale };
    wg_neon_tube(c, (wg_box){ 0, 0, c->w, c->h }, bead, s.n, s.closed, wg_gate_rgb(g));
    sheet(c, scale, wg_course_marker(course, i));
}

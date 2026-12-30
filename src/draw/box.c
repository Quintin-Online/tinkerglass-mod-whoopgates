// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/box.h"

#include <math.h>
#include <stddef.h>

#include "draw/over.h"

static uint32_t part(double alpha) { return (uint32_t)(255 * alpha + 0.5); }

/* in_y: the pixels' distance in from the nearer of the upper and the lower side. Only a corner's are worked out one by one. */
static void fill_row(uint32_t *row, const wg_box *box, int x0, int x1, int in_y, int round, uint32_t rgb, double alpha) {
    const uint32_t full = part(alpha);
    for (int x = x0; x < x1; x++) {
        const int in_x = x - box->x0 < box->x1 - 1 - x ? x - box->x0 : box->x1 - 1 - x, corner = in_x < round && in_y < round;
        const uint32_t a = corner ? part(alpha * wg_covered((float)(round - hypot(round - in_x - 0.5, round - in_y - 0.5)))) : full;
        if (a) row[x] = wg_over(row[x], rgb, a);
    }
}

void wg_box_fill(const wg_canvas *c, wg_box box, int round, uint32_t rgb, double alpha) {
    const int x0 = (int)fmax(box.x0, 0), x1 = (int)fmin(box.x1, c->w), y1 = (int)fmin(box.y1, c->h);
    for (int y = (int)fmax(box.y0, 0); y < y1 && x0 < x1; y++) {
        fill_row(c->px + (size_t)y * (size_t)c->w, &box, x0, x1, (int)fmin(y - box.y0, box.y1 - 1 - y), round, rgb, alpha);
        wg_canvas_tell(c, y, x0, x1);
    }
}

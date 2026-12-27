// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/numbers.h"

#include <math.h>
#include <stdio.h>

#include "draw/letter.h"
#include "draw/shape.h"

#define OF_GATE 0.42            /* a number's height, in widths of its gate */
#define HIGH_MIN 52.0           /* pixels: it can be read far away */
#define HIGH_MAX 106.0          /* and is not in the way nearby */
#define STEP 2                  /* its heights: 28, each is drawn once and kept for a while (draw/glyph.h) */
#define GAP 12.0                /* above the tube, pixels */
#define OTHERS 0.5              /* how strong those of the gates that are not next are */
#define NEAR_MM 350.0           /* from here on it is gone, */
#define FADE_MM 400.0           /* so far before it begins to go */

static double strength(double away, int is_next) { return fmin(fmax((away - NEAR_MM) / FADE_MM, 0), 1) * (is_next ? 1 : OTHERS); }

/* round l's x */
static void digits(const wg_canvas *c, wg_box within, int number, wg_letter l) {
    char text[12];
    const int n = snprintf(text, sizeof text, "%d", number);
    const int wide = wg_glyph_width(l.high);
    l.x -= wide * (n - 1) / 2.0;
    for (int i = 0; i < n; i++, l.x += wide) wg_letter_draw(c, within, text[i], &l);
}

void wg_numbers_draw(const wg_flight *f, int64_t ms, const wg_route *r, int next, const wg_canvas *c, int dx, int dy) {
    const wg_box picture = wg_flight_box(f, c->w, c->h, dx, dy);
    const double focal = wg_lens_focal(&f->lens);
    for (int i = 0; i < r->n; i++) {
        wg_pose p;
        wg_gate gate;
        double middle[2], half, at[2], away;
        if (wg_gate_of(r->number[i], &gate) < 0 || wg_track_at(&f->track[r->number[i] - 1], ms, &p) < 0) continue;
        wg_shape_opening(&gate, middle, &half);
        if (wg_flight_spot(f, &p, middle[0], middle[1] - half - 2 * TG_GATE_TUBE_MM, at, &away) < 0) continue;
        const int high = STEP * (int)lround(fmin(fmax(OF_GATE * 2 * half * focal / away, HIGH_MIN), HIGH_MAX) / STEP);
        digits(c, picture, i + 1, (wg_letter){ at[0] + dx, at[1] + dy - GAP, strength(away, i == next), high });
    }
}

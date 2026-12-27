// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/numbers.h"

#include <math.h>
#include <stdio.h>

#include "draw/flags.h"
#include "draw/shape.h"
#include "draw/text.h"

#define OF_GATE 0.42            /* a number's height, in widths of its gate */
#define HIGH_MIN 52.0           /* pixels: it can be read far away */
#define HIGH_MAX 106.0          /* and is not in the way nearby */
#define FLAGS_MAX 84.0          /* they are wider than a number: a larger drawing is not kept (draw/glyph.h) */
#define STEP 2                  /* its heights: 28, each is drawn once and kept for a while (draw/glyph.h) */
#define GAP 12.0                /* above the tube, pixels */
#define OTHERS 0.5              /* how strong those of the gates that are not next are */
#define NEAR_MM 350.0           /* from here on it is gone, */
#define FADE_MM 400.0           /* so far before it begins to go */

static double strength(double away, int is_next) { return fmin(fmax((away - NEAR_MM) / FADE_MM, 0), 1) * (is_next ? 1 : OTHERS); }

/* round l's x */
static void draw(const wg_canvas *c, wg_box within, const char *text, wg_letter l) {
    l.x -= wg_text_width(text, l.high, l.style) / 2.0;
    wg_text_draw(c, within, text, l);
}

void wg_numbers_draw(const wg_flight *f, int64_t ms, const wg_signs *s, const wg_canvas *c, int dx, int dy) {
    const wg_route *r = s->track;
    const wg_box picture = wg_flight_box(f, c->w, c->h, dx, dy);
    const double focal = wg_lens_focal(&f->lens);
    for (int i = 0; i < r->n; i++) {
        const int flags = s->finish && !i;
        if (!flags && !s->numbers) continue;
        wg_pose p;
        wg_gate gate;
        double middle[2], half, at[2], away;
        char text[12] = { WG_FLAGS };
        if (wg_gate_of(r->number[i], &gate) < 0 || wg_track_at(&f->track[r->number[i] - 1], ms, &p) < 0) continue;
        wg_shape_opening(&gate, middle, &half);
        if (wg_flight_spot(f, &p, middle[0], middle[1] - half - 2 * TG_GATE_TUBE_MM, at, &away) < 0) continue;
        const int high = STEP * (int)lround(fmin(fmax(OF_GATE * 2 * half * focal / away, HIGH_MIN), flags ? FLAGS_MAX : HIGH_MAX) / STEP);
        if (!flags) snprintf(text, sizeof text, "%d", i + 1);
        draw(c, picture, text, (wg_letter){ at[0] + dx, at[1] + dy - GAP, strength(away, flags || i == s->next), high, WG_EDGED, WG_WHITE });
    }
}

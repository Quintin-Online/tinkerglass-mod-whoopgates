// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/heading.h"

#include "draw/text.h"
#include "fly/display/drawn/centred.h"

/* What the words stand on, below the picture's upper edge, and how high they are, pixels. */
#define LINE 250
#define HIGH 60
#define BELOW_LINE 320
#define BELOW_HIGH 40

void wg_heading_draw(const wg_told *t, const wg_canvas *c, wg_box picture) {
    wg_centred_draw(t->label, picture.y0 + LINE, HIGH, t->tone == WG_GOOD ? WG_GREEN : WG_WHITE, c, picture);
    wg_centred_draw(t->value, picture.y0 + BELOW_LINE, BELOW_HIGH, WG_WHITE, c, picture);
}

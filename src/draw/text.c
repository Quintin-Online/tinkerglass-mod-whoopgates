// SPDX-License-Identifier: AGPL-3.0-or-later
#include "draw/text.h"

void wg_text_draw(const wg_canvas *c, wg_box within, const char *text, wg_letter l) {
    for (double left = l.x; *text; text++) {
        const int wide = wg_glyph_width(*text, l.high, l.style);
        l.x = left + wide / 2.0;
        wg_letter_draw(c, within, *text, &l);
        left += wide;
    }
}

int wg_text_width(const char *text, int high, int style) {
    int wide = 0;
    for (; *text; text++) wide += wg_glyph_width(*text, high, style);
    return wide;
}

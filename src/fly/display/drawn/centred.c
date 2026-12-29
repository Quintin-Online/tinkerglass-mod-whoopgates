// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/centred.h"

#include "draw/text.h"

void wg_centred_draw(const char *text, double line, int high, uint32_t rgb, const wg_canvas *c, wg_box picture) {
    const double x = (picture.x0 + picture.x1 - wg_text_width(text, high, WG_EDGED)) / 2.0;
    wg_text_draw(c, picture, text, (wg_letter){ x, line, 1, high, WG_EDGED, rgb });
}

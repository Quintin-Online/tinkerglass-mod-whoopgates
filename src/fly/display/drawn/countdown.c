// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/countdown.h"

#include <stdio.h>

#include "draw/text.h"
#include "fly/display/drawn/numbers.h"
#include "race/games/timed.h"

#define HIGH ((int)WG_NUMBER_HIGH)

void wg_countdown_draw(int calls, const wg_canvas *c, wg_box picture) {
    if (calls == WG_TIMED_SILENT) return;
    char text[12] = "GO";
    if (calls != WG_TIMED_GO) snprintf(text, sizeof text, "%d", calls);
    const double x = (picture.x0 + picture.x1 - wg_text_width(text, HIGH, WG_EDGED)) / 2.0, line = (picture.y0 + picture.y1 + HIGH) / 2.0;
    wg_text_draw(c, picture, text, (wg_letter){ x, line, 1, HIGH, WG_EDGED, calls == WG_TIMED_GO ? WG_GREEN : WG_WHITE });
}

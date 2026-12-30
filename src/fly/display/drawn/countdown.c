// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/drawn/countdown.h"

#include "draw/text.h"
#include "fly/display/drawn/centred.h"
#include "fly/display/drawn/numbers.h"
#include "race/games/timed.h"
#include "text/write.h"

#define HIGH ((int)WG_NUMBER_HIGH)

void wg_countdown_draw(int calls, const wg_canvas *c, wg_box picture) {
    if (calls == WG_TIMED_SILENT) return;
    char text[12] = "GO";
    if (calls != WG_TIMED_GO) wg_write(text, sizeof text, "%d", calls);
    wg_centred_draw(text, (picture.y0 + picture.y1 + HIGH) / 2.0, HIGH, calls == WG_TIMED_GO ? WG_GREEN : WG_WHITE, c, picture);
}

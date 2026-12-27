// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/display/places.h"

#include <math.h>

#include "draw/text.h"

#define PANEL_W 1920
#define LABEL_HIGH 20
#define VALUE_HIGH 40
#define VALUE_BELOW 32          /* from the label's top to the value's */
#define LABEL_RGB 0xafafb9

const wg_places wg_places_usual = { {
    [WG_LAP] = { 18, 30 }, [WG_TIME] = { 18, 134 }, [WG_NEXT] = { 18, 238 },
    [WG_LAST] = { 1698, 30 }, [WG_BEST] = { 1698, 134 }, [WG_BEST3] = { 1698, 238 },
} };

static const uint32_t value_rgb[] = { [WG_PLAIN] = WG_WHITE, [WG_GOOD] = 0x46eb64, [WG_BAD] = 0xff3c3c };

static void draw(const wg_told *t, int x, int y, const wg_canvas *c) {
    const wg_box all = { 0, 0, c->w, c->h };
    wg_text_draw(c, all, t->label, (wg_letter){ x, y + LABEL_HIGH, 1, LABEL_HIGH, t->tone == WG_BAD ? value_rgb[WG_BAD] : LABEL_RGB });
    wg_text_draw(c, all, t->value, (wg_letter){ fmin(x, c->w - wg_text_width(t->value, VALUE_HIGH)), y + VALUE_BELOW + VALUE_HIGH, 1, VALUE_HIGH, value_rgb[t->tone] });
}

void wg_places_draw(const wg_places *p, const wg_board *b, const wg_canvas *c) {
    for (int i = 0; i < WG_ITEMS; i++) {
        const int x = p->at[i].x, right = x > PANEL_W / 2;
        if (b->item[i].label[0]) draw(&b->item[i], right ? c->w - (PANEL_W - x) : x, p->at[i].y, c);
    }
}

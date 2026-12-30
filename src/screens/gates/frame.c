// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/gates/frame.h"

#include <stddef.h>
#include <string.h>

#include "screens/gates/preview.h"
#include "text/write.h"

/* The free part of the popup's card below four rows, above the line that tells the keys (device/lib/ui/draw.c, pane_draw). */
#define GATE_X 690
#define GATE_Y 650
#define GATE_W 864
#define GATE_H 280

/* The gate on a dark tile, as its light is seen in a dark room. */
static void show_gate(tg_ui *ui, const wg_course *course, int i) {
    static uint32_t px[GATE_W * GATE_H];
    static uint8_t tiles[WG_TILES(GATE_W) * WG_TILES(GATE_H)];
    memset(px, 0, sizeof px);
    wg_preview_draw(&(wg_canvas){ px, tiles, GATE_W, GATE_H }, course, i);
    tg_ui_rect(ui, GATE_X, GATE_Y, GATE_W, GATE_H, 18, 0xff000000 | tg_ui_color(ui, TG_PAL_TILE));
    for (int y = 0; y < GATE_H; y++) {
        uint32_t *to = tg_ui_pixels(ui) + (ptrdiff_t)(GATE_Y + y) * TG_UI_W + GATE_X;
        for (int x = 0; x < GATE_W; x++) {
            const uint32_t over = px[y * GATE_W + x], a = over >> 24;
            if (!a) continue;
            uint32_t mixed = 0xff000000;
            for (int s = 0; s < 24; s += 8) mixed |= ((over >> s & 255) * a + (to[x] >> s & 255) * (255 - a) + 127) / 255 << s;
            to[x] = mixed;
        }
    }
}

void wg_frame_show(tg_ui *ui, const wg_frame *f) {
    const tg_ui_tab tab = { .label = "Gates", .icon = TG_ICON_SETTINGS };
    char hint[48];
    wg_write(hint, sizeof hint, "BACK  %s", f->back);
    const tg_ui_screen screen = {
        .tabs = &tab, .ntabs = 1, .focus = 1, .dim_rail = 1,
        .head = { .title = f->title, .note = f->note, .note_failed = 1, .status = "" },
        .items = f->rows, .n = f->n, .sel = f->sel, .hint = hint,
    };
    tg_ui_pane(ui, &screen);
    if (f->course) show_gate(ui, f->course, f->gate);
    tg_ui_present(ui);
}

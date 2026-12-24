// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/frame.h"

#include <stdio.h>

void wg_frame_show(tg_ui *ui, const wg_frame *f) {
    const tg_ui_tab tab = { .label = "Gates", .icon = TG_ICON_SETTINGS };
    char hint[48];
    snprintf(hint, sizeof hint, "BACK  %s", f->back);
    const tg_ui_screen screen = {
        .tabs = &tab, .ntabs = 1, .focus = 1, .dim_rail = 1,
        .head = { .title = f->title, .note = f->note, .note_failed = 1, .status = "" },
        .items = f->rows, .n = f->n, .sel = f->sel, .hint = hint,
    };
    tg_ui_pane(ui, &screen);
    tg_ui_present(ui);
}
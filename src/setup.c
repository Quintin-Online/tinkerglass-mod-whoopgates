/*
 * setup.c — the program behind the console's Design gates: shows that screen. Nothing is kept: the printed
 * markers say what each gate looks like.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include "app.h"
#include "screens/gates/frame.h"
#include "screens/gates/gates.h"
#include "screens/gates/generate.h"
#include "screens/shared/console.h"
#include "tg_ui.h"
#include "tgc.h"


/* WG_BACK or WG_CLOSE, as the user leaves */
static int run(tg_ui *ui) {
    static wg_gates g;
    wg_gates_begin(&g);
    int did = WG_CHANGED;
    while (did != WG_BACK && did != WG_CLOSE) {
        if (did != WG_NOTHING)
            wg_frame_show(ui, &(wg_frame){ .title = g.title, .note = g.note, .rows = g.rows, .n = g.n, .sel = g.sel,
                                           .back = g.open < 0 ? "to tinkerglass" : "all gates",
                                           .course = g.open < 0 ? NULL : &g.course, .gate = g.open });
        did = wg_gates_key(&g, tg_ui_key(ui, -1));
        if (did == WG_GENERATE) did = wg_generate(ui, &g.course) < 0 ? WG_CLOSE : WG_CHANGED;
    }
    return did;
}

int main(void) {
    tg_ui *ui = tg_ui_open_popup(WG_APP);
    if (!ui) {
        tgc_log('E', WG_APP, "cannot show the Design gates screen");
        return 1;
    }
    tg_ui_key_sounds(ui);
    int left = run(ui);
    tg_ui_close(ui);
    if (left == WG_BACK) wg_console_open();
    return 0;
}
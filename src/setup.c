/*
 * setup.c — the program behind the console's Gates: shows the Gates screen. Nothing is kept: the printed
 * markers say what each gate looks like.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include "app.h"
#include "screens/frame.h"
#include "screens/gates.h"
#include "screens/generate.h"
#include "tg_ui.h"
#include "tgc.h"


static void run(tg_ui *ui) {
    static wg_gates g;
    wg_gates_begin(&g);
    for (int did = WG_CHANGED; did != WG_CLOSE;) {
        if (did != WG_NOTHING)
            wg_frame_show(ui, &(wg_frame){ .title = g.title, .note = g.note, .rows = g.rows, .n = g.n, .sel = g.sel,
                                           .back = g.open < 0 ? "close" : "all gates" });
        did = wg_gates_key(&g, tg_ui_key(ui, -1));
        if (did == WG_GENERATE) did = wg_generate(ui, &g.course) < 0 ? WG_CLOSE : WG_CHANGED;
    }
}

int main(void) {
    tg_ui *ui = tg_ui_open_popup(WG_APP);
    if (!ui) {
        tgc_log('E', WG_APP, "cannot show the Gates screen");
        return 1;
    }
    tg_ui_key_sounds(ui);
    run(ui);
    tg_ui_close(ui);
    return 0;
}
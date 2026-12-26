// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/gates/generate.h"

#include <stdio.h>

#include "print/card.h"
#include "print/save.h"
#include "print/sheet.h"
#include "screens/gates/frame.h"
#include "tg_whoopgates_contract.h"

enum { ROW_PAPER, ROW_SEND, ROW_SAVE, ROWS };

/* why there are no sheets; tone: tg_ui_detail's */
static const struct { const char *title, *text; int tone; } NO_SHEETS[] = {
    [WG_CARD_NONE] = { "Nothing to print yet", "No microSD card. Put one in and try again.", 1 },
    [WG_CARD_FULL] = { "Nothing to print yet", "The card is full. Nothing was saved.", 1 },
    [WG_CARD_FAILED] = { "Nothing to print yet", "The card could not be written. Nothing was saved.", 1 },
    [WG_CARD_NO_MEMORY] = { "Print gates", "Not enough memory for the sheets.", 2 },
};

/* The sheets are on the card: how to get them from there. */
static int saved(tg_ui *ui, const char *name, int row) {
    char text[200];
    if (row == ROW_SEND) snprintf(text, sizeof text, "%s is ready. Switch Network on, then AirDrop. Open the address AirDrop shows and download the file there.", name);
    else snprintf(text, sizeof text, "Saved as %s/%s. Take the card out and print the file from a computer.", TG_CARD_FOLDER, name);
    return tg_ui_detail(ui, "Print all pages at 100 % size", text, 0);
}

/* Makes the sheets, saves them on the card and tells what to do next; -1 when the user leaves the console. */
static int make(tg_ui *ui, const wg_course *c, int paper, int row) {
    char name[WG_SHEETS_NAME];
    const int did = wg_sheets_save(c, paper, name);
    return did == WG_CARD_SAVED ? saved(ui, name, row) : tg_ui_detail(ui, NO_SHEETS[did].title, NO_SHEETS[did].text, NO_SHEETS[did].tone);
}

int wg_generate(tg_ui *ui, const wg_course *c) {
    for (int paper = 0, sel = ROW_PAPER;;) {
        const tg_ui_item rows[ROWS] = {
            [ROW_PAPER] = { .label = "Paper", .value = wg_papers[paper], .kind = TG_ITEM_CHOICE },
            [ROW_SEND] = { .label = "Send over Wi-Fi", .detail = "With the AirDrop mod", .kind = TG_ITEM_ACTION },
            [ROW_SAVE] = { .label = "Save to microSD", .detail = "Then print it from a computer", .kind = TG_ITEM_ACTION },
        };
        wg_frame_show(ui, &(wg_frame){ .title = "Print gates", .note = "", .rows = rows, .n = ROWS, .sel = sel, .back = "all gates" });
        int key = tg_ui_key(ui, -1);
        if (key == TG_UI_EXIT) return -1;
        if (key == TG_UI_BACK) return 0;
        if (key == TG_UI_UP && sel > 0) sel--;
        if (key == TG_UI_DOWN && sel < ROWS - 1) sel++;
        if (sel == ROW_PAPER) {
            int step = (key == TG_UI_RIGHT || key == TG_UI_OK) - (key == TG_UI_LEFT);
            paper = (paper + step + TG_PAPER_NAMES_COUNT) % TG_PAPER_NAMES_COUNT;
        } else if (key == TG_UI_OK && make(ui, c, paper, sel) < 0) return -1;
    }
}
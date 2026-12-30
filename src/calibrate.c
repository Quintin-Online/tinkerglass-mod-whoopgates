/*
 * calibrate.c — the program behind Calibrate lens: has the drone turned until its camera has seen the calibration page all
 * over its picture, takes pictures of it on the way, and saves the lens as soon as they tell it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "lens/calibrate.h"
#include "lens/flown.h"
#include "lens/keep.h"
#include "log/log.h"
#include "log/long_line.h"
#include "screens/lens/guide.h"
#include "screens/shared/console.h"
#include "see/picture/panel.h"
#include "tg_ui.h"
#include "tgc.h"

#define BETWEEN_MS 30           /* pictures, for the other programs */
#define FRESH_MS 700            /* a part that was seen is shown as done for so long */
#define MARKS (WG_PAGE_MARKS + 8)
#define NONE (-2)               /* nothing is shown yet */

/* told: whether the log has it already. */
static void show(tg_ui *ui, const wg_video *v, const wg_guide *g, int told) {
    wg_long_line l = { 0 };
    wg_guide_draw(ui, v, g);
    tg_ui_present(ui);
    if (told) return;
    wg_long_line_add(&l, "calibrate: %s%s", g->todo >= 0 && g->seen == WG_ALL_PARTS ? "Almost done: " : "", wg_guide_text(g));
    if (g->distance_pct) wg_long_line_add(&l, ": %d %% of this distance", g->distance_pct);
    wg_log_info("%s", l.text);
}

typedef struct { wg_panel *panel; wg_finder *finder; uint8_t *room; int w, h; } eye;

/* What the camera sees now. As wg_calibration_see; -1 without a picture, -2 without memory. */
static int look(eye *e, wg_calibration *c, wg_video *v) {
    wg_mark mark[MARKS] = { 0 };
    if (wg_panel_look(e->panel, v) < 0) return -1;
    if (v->w != e->w || v->h != e->h) {         /* another picture size is another start */
        free(e->room);
        e->room = malloc((size_t)v->w * (size_t)v->h);
        if (!e->room) return -2;
        e->w = v->w;
        e->h = v->h;
        wg_calibration_begin(c, v->w, v->h);
    }
    if (wg_panel_copy(e->panel, v, 0, 0, v->w, v->h, e->room, v->w) < 0) return -1;
    int64_t ms = tgc_mono_ms();
    return wg_calibration_see(c, mark, wg_find(e->finder, e->room, v->w, v->h, v->w, mark, MARKS), ms);
}

/* How far it is: what is on the screen, the parts just seen and since when, and the looks since the last picture taken and how long they took */
typedef struct { wg_guide shown; unsigned fresh; int64_t fresh_ms, took; int looks; } progress;

/* The lens, if the pictures tell it. 1; 0: another picture is needed; -2: there can be no more. */
static int tell_lens(const wg_calibration *c, wg_lens *lens) {
    wg_fitted how;
    if (wg_calibration_lens(c, lens, &how) == 0) {
        wg_log_info("lens %d x %d: %.1f %.1f %.1f %.1f %.4f %.4f, off by %.2f pixels, from %d pictures", c->w, c->h, lens->fx, lens->fy, lens->cx, lens->cy, lens->k1, lens->k2, how.error, c->n);
        return 1;
    }
    if (c->seen == WG_ALL_PARTS) wg_log_info("lens not told by %d pictures: off by %.2f pixels, focal length sure to %.1f %%", c->n, how.error, how.unsure * 100);
    return c->n == WG_VIEWS ? -2 : 0;
}

/* A picture was taken; before: the parts seen until then. The next one tells what is to be done now. */
static void show_taken(tg_ui *ui, const wg_video *v, const wg_calibration *c, unsigned before, progress *p) {
    wg_log_info("calibrate: taken after %d looks of %d ms", p->looks, (int)(p->took / p->looks));
    p->looks = 0;
    p->took = 0;
    p->fresh = c->seen & ~before;
    p->fresh_ms = tgc_mono_ms();
    if (c->seen == WG_ALL_PARTS) show(ui, v, &(wg_guide){ c->seen, p->fresh, c->next, WG_TAKEN, 0 }, 0);
    p->shown.todo = NONE;
}

static void show_todo(tg_ui *ui, const wg_video *v, const wg_calibration *c, int todo, progress *p) {
    if (tgc_mono_ms() - p->fresh_ms > FRESH_MS) p->fresh = 0;
    const wg_guide now = { c->seen, p->fresh, c->next, todo, todo == WG_CLOSER || todo == WG_FURTHER ? c->distance_pct : 0 };
    if (memcmp(&now, &p->shown, sizeof now) != 0) show(ui, v, &now, now.todo == p->shown.todo && now.distance_pct == p->shown.distance_pct);
    p->shown = now;
}

/* Has the drone turned until its pictures tell the lens. 1, or 0 when the user goes back, -1 without memory, -2 when
 * there are as many pictures as there can be and they do not tell it, -3 when the user leaves the console. */
static int pictures(tg_ui *ui, eye *e, wg_calibration *c, wg_lens *lens) {
    progress p = { .shown = { .todo = NONE } };
    for (;;) {
        wg_video v;
        const int64_t from = tgc_mono_ms();
        const unsigned before = c->seen;
        const int todo = look(e, c, &v);
        if (todo == -2) return -1;
        p.took += tgc_mono_ms() - from;
        p.looks++;
        if (todo == WG_TAKEN) {
            show_taken(ui, &v, c, before, &p);
            const int told = tell_lens(c, lens);
            if (told) return told;
        } else show_todo(ui, &v, c, todo, &p);
        const int key = tg_ui_key(ui, BETWEEN_MS);
        if (key == TG_UI_BACK) return 0;
        if (key == TG_UI_EXIT) return -3;
    }
}

/* As the lens of the drone flown now. Whether it is saved */
static int save(const char *data, const wg_calibration *c, const wg_lens *lens) {
    const char *const which = wg_lens_flown();
    const int saved = wg_lens_save(data, which, c->w, c->h, lens) == 0;
    if (saved) wg_log_info("the %s lens is saved", which);
    else wg_log_error_why("the %s lens cannot be saved", which);
    return saved;
}

/* 0, or -1 when it fails. back: whether the user goes back to the console. */
static int run(tg_ui *ui, eye *e, const char *data, int *back) {
    static wg_calibration c;
    for (;;) {
        wg_lens lens;
        int done = pictures(ui, e, &c, &lens);
        *back = done == 0;
        if (done == -1) return -1;
        if (done == 0 || done == -3) return 0;
        if (done == 1) {
            const int saved = save(data, &c, &lens);
            *back = tg_ui_detail(ui, saved ? "Calibration is done" : "The lens could not be saved", saved ? "The lens is saved. You can fly the gates now.\n\nPress OK to go back to tinkerglass, put up the AprilTags and switch Show gates on. If it is on already, switch it off and on again." : "Is the storage full? Open Calibrate lens and try again.", saved ? 0 : 2) >= 0;
            return saved ? 0 : -1;
        }
        wg_log_info("the pictures do not tell the lens");
        int again = tg_ui_dialog(ui, "The pictures do not fit together", "Put the page up flat, hold the drone in one place in front of it and only turn it.", "Start again", "To tinkerglass", 0);
        *back = again == 0;
        if (again <= 0) return 0;
        wg_calibration_begin(&c, e->w, e->h);
    }
}

int main(void) {
    const char *data = getenv("TG_DATA_DIR");
    eye e = { 0 };
    int result = -1, back = 0;
    if (!data) {
        wg_log_error("no TG_DATA_DIR: start it from the console");
        return 1;
    }
    e.panel = wg_panel_open();
    e.finder = wg_finder_open(2);
    tg_ui *ui = e.panel && e.finder ? tg_ui_open_popup_at(WG_APP, 0, 0, TG_UI_W, TG_UI_H) : NULL;
    if (ui) {
        tg_ui_key_sounds(ui);
        result = run(ui, &e, data, &back);
        tg_ui_close(ui);
        if (back) wg_console_open();
    } else wg_log_error("cannot show the Calibrate lens screen");
    if (e.finder) wg_finder_close(e.finder);
    if (e.panel) wg_panel_close(e.panel);
    free(e.room);
    return result < 0;
}

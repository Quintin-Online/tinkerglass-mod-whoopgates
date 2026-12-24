/*
 * calibrate.c — the program behind Calibrate lens: has the drone turned until its camera has seen the calibration page all
 * over its picture, takes pictures of it on the way, and saves the lens as soon as they tell it.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include "app.h"
#include "lens/calibrate.h"
#include "lens/keep.h"
#include "screens/console.h"
#include "screens/drone.h"
#include "see/panel.h"
#include "tg_ui.h"
#include "tgc.h"

#define BETWEEN_MS 30           /* pictures, for the other programs */
#define CARD_W 1240
#define CARD_H 230
#define CARD_MARGIN 40
#define DRONE_W 300
#define GAP 6                   /* between the frames and their part's edge */
#define MARKS (WG_PAGE_MARKS + 8)

/* Over the live picture: a frame round each part of it that is still to be seen, and a card with what is to be done, as a picture and as text. */
static void show(tg_ui *ui, const wg_video *v, unsigned missing, int todo, const char *text) {
    static uint8_t tiles[WG_TILES(TG_UI_W) * WG_TILES(TG_UI_H)];
    static const char *const hint[] = { "Put the page up flat. Hold the drone in one place", "and only turn it: the page is to be seen in all green frames", "BACK  close" };
    uint32_t *px = tg_ui_pixels(ui), white = tg_ui_color(ui, TG_PAL_TEXT);
    const int x = (TG_UI_W - CARD_W) / 2, y = TG_UI_H - CARD_MARGIN - CARD_H;
    for (int i = 0; i < TG_UI_W * TG_UI_H; i++) px[i] = 0;
    for (int i = 0; i < WG_PARTS; i++) if (missing >> i & 1) {
        int w = v->w / TG_CALIBRATION_PARTS_ACROSS, h = v->h / TG_CALIBRATION_PARTS_DOWN;
        /* the canvas is the whole panel, whatever its mode */
        int left = (v->dx + i % TG_CALIBRATION_PARTS_ACROSS * w) * TG_UI_W / v->panel_w, top = (v->dy + i / TG_CALIBRATION_PARTS_ACROSS * h) * TG_UI_H / v->panel_h;
        tg_ui_outline(ui, left + GAP, top + GAP, w * TG_UI_W / v->panel_w - 2 * GAP, h * TG_UI_H / v->panel_h - 2 * GAP, 24, 6, TG_UI_DOT_GREEN);
    }
    tg_ui_rect(ui, x, y, CARD_W, CARD_H, 24, 0xe0101418);
    wg_drone_draw(&(wg_canvas){ px, tiles, TG_UI_W, TG_UI_H }, (wg_box){ x + 10, y + 5, x + DRONE_W, y + CARD_H - 5 }, todo);
    tg_ui_text(ui, TG_FONT_STRONG, x + DRONE_W + 20, y + 25, text, white);
    for (int i = 0; i < 3; i++) tg_ui_text(ui, TG_FONT_SMALL, x + DRONE_W + 20, y + 90 + i * 42, hint[i], white);
    tg_ui_present(ui);
    tgc_log('I', WG_APP, "calibrate: %s", text);
}

typedef struct { wg_panel *panel; wg_finder *finder; uint8_t *room; int w, h; } eye;

/* What the camera sees now. As wg_calibration_see; -1 without a picture, -2 without memory. */
static int look(eye *e, wg_calibration *c, wg_video *v) {
    wg_mark mark[MARKS];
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

#define ALMOST "Almost done: "          /* every part has been seen */
static const char *const TODO[] = {
    [WG_SHOW_PAGE] = "Point the drone at the calibration page", [WG_CLOSER] = "Move the drone closer", [WG_FURTHER] = "Move the drone back",
    [WG_LEFT] = "Turn the nose right", [WG_RIGHT] = "Turn the nose left",         /* the page goes the other way in the picture */
    [WG_UP] = "Turn the nose down", [WG_DOWN] = "Turn the nose up",
    [WG_SLOWER] = "Hold the drone still", [WG_TILT] = "Move to one side, turn back to the page",
};

/* Has the drone turned until its pictures tell the lens. 1, or 0 when the user goes back, -1 without memory, -2 when
 * there are as many pictures as there can be and they do not tell it, -3 when the user leaves the console. */
static int pictures(tg_ui *ui, eye *e, wg_calibration *c, wg_lens *lens) {
    int64_t took = 0;
    for (int shown = -1, looks = 0;;) {
        wg_video v;
        int64_t from = tgc_mono_ms();
        int todo = look(e, c, &v);
        if (todo == -2) return -1;
        took += tgc_mono_ms() - from;
        looks++;
        if (todo == WG_TAKEN) {
            wg_fitted how;
            tgc_log('I', WG_APP, "calibrate: taken after %d looks of %d ms", looks, (int)(took / looks));
            looks = 0;
            took = 0;
            if (c->seen == WG_ALL_PARTS) show(ui, &v, 0, WG_TAKEN, ALMOST "one moment");
            shown = -1;
            if (wg_calibration_lens(c, lens, &how) == 0) {
                tgc_log('I', WG_APP, "lens %d x %d: %.1f %.1f %.1f %.1f %.4f %.4f, off by %.2f pixels, from %d pictures", c->w, c->h, lens->fx, lens->fy, lens->cx, lens->cy, lens->k1, lens->k2, how.error, c->n);
                return 1;
            }
            if (c->seen == WG_ALL_PARTS) tgc_log('I', WG_APP, "lens not told by %d pictures: off by %.2f pixels, focal length sure to %.1f %%", c->n, how.error, how.unsure * 100);
            if (c->n == WG_VIEWS) return -2;
        } else {                                /* taken: the next picture tells what is to be done now */
            int distance = todo == WG_CLOSER || todo == WG_FURTHER ? c->distance_pct : 0;
            unsigned missing = todo == -1 ? 0 : WG_ALL_PARTS & ~c->seen;
            int now = (int)((unsigned)distance << 16 | missing << 4 | (unsigned)(todo + 1));
            if (now != shown) {
                char text[96] = "No picture from the drone", far[40] = "";
                if (distance) snprintf(far, sizeof far, ": %d %% of this distance", distance);
                if (todo != -1) snprintf(text, sizeof text, "%s%s%s", missing ? "" : ALMOST, TODO[todo], far);
                show(ui, &v, missing, todo, text);
            }
            shown = now;
        }
        int key = tg_ui_key(ui, BETWEEN_MS);
        if (key == TG_UI_BACK) return 0;
        if (key == TG_UI_EXIT) return -3;
    }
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
            int saved = wg_lens_save(data, c.w, c.h, &lens) == 0;
            *back = tg_ui_detail(ui, saved ? "Calibration is done" : "The lens could not be saved", saved ? "The lens is saved. You can fly the gates now: put up their AprilTags and switch Show gates on. If it is on already, switch it off and on again." : "Is the storage full? Open Calibrate lens and try again.", saved ? 0 : 2) >= 0;
            return saved ? 0 : -1;
        }
        tgc_log('W', WG_APP, "the pictures do not tell the lens");
        int again = tg_ui_dialog(ui, "The pictures do not fit together", "Put the page up flat, hold the drone in one place in front of it and only turn it.", "Start again", "Close", 0);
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
        tgc_log('E', WG_APP, "no TG_DATA_DIR: start it from the console");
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
    } else tgc_log('E', WG_APP, "cannot show the Calibrate lens screen");
    if (e.finder) wg_finder_close(e.finder);
    if (e.panel) wg_panel_close(e.panel);
    free(e.room);
    return result < 0;
}

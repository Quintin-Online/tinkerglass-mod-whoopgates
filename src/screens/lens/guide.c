// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/lens/guide.h"

#include <math.h>
#include <string.h>

#include "draw/neon.h"
#include "lens/calibrate.h"
#include "screens/lens/drone.h"
#include "text/write.h"

#define CARD_W 980
#define CARD_H 190
#define CARD_MARGIN 30
#define CARD 0xf0101418
#define DRONE_W 230
#define TEXT_X (DRONE_W + 20)   /* from the card's left side */
#define EDGE 28                 /* from its right side */
#define TITLE_Y 16
#define HINT_Y 76
#define FOOT_Y 128
#define GAP 6                   /* between the frames and their part's edge */
#define ROUND 24
#define NEXT TG_UI_DOT_AMBER
#define OTHER 0xa0c8d0d4
#define PIP_W 22                /* a part's place in the row that counts them */
#define PIP_H 14
#define DIM 0xff39454b
#define HALF_W 180
#define SCALE_W (2 * HALF_W)
#define FARTHEST 4.0            /* the scale's ends: so many times too far, or too near */

static const char *const TODO[] = {
    [WG_SHOW_PAGE] = "Point the drone at the calibration page", [WG_CLOSER] = "Move closer", [WG_FURTHER] = "Move back",
    [WG_LEFT] = "Turn the nose right", [WG_RIGHT] = "Turn the nose left",         /* the page goes the other way in the picture */
    [WG_UP] = "Turn the nose down", [WG_DOWN] = "Turn the nose up",
    [WG_SLOWER] = "Hold the drone still", [WG_TILT] = "Move to one side, turn back to the page", [WG_TAKEN] = "One moment",
};

const char *wg_guide_text(const wg_guide *g) { return g->todo < 0 ? "No picture from the drone" : TODO[g->todo]; }

static const char *hint(const wg_guide *g) {
    if (g->todo < 0) return "";
    if (g->seen == WG_ALL_PARTS) return "Almost done";
    if (g->todo == WG_SHOW_PAGE) return g->seen ? "" : "Put the page up flat";
    /* a page slid over the picture can give a wrong lens (lens/calibrate.c, SURE) */
    return g->todo >= WG_LEFT && g->todo <= WG_DOWN ? "Stay in one place, only turn the drone" : "";
}

/* a part of the picture on the canvas, which is the whole panel, whatever its mode */
static wg_box part(const wg_video *v, int i) {
    const int w = v->w / TG_CALIBRATION_PARTS_ACROSS, h = v->h / TG_CALIBRATION_PARTS_DOWN;
    const int x = v->dx + i % TG_CALIBRATION_PARTS_ACROSS * w, y = v->dy + i / TG_CALIBRATION_PARTS_ACROSS * h;
    return (wg_box){ x * TG_UI_W / v->panel_w + GAP, y * TG_UI_H / v->panel_h + GAP, (x + w) * TG_UI_W / v->panel_w - GAP, (y + h) * TG_UI_H / v->panel_h - GAP };
}

static uint32_t frame_colour(int fresh, int next) {
    if (fresh) return TG_UI_DOT_GREEN;
    return next ? NEXT : OTHER;
}

static void frames(tg_ui *ui, const wg_canvas *c, const wg_video *v, const wg_guide *g) {
    for (int i = 0; i < WG_PARTS; i++) {
        const int fresh = (int)(g->fresh >> i & 1), next = i == g->next;
        if (g->seen >> i & 1 && !fresh) continue;
        const wg_box b = part(v, i);
        tg_ui_outline(ui, b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, ROUND, fresh || next ? 10 : 3, frame_colour(fresh, next));
        if (!fresh) continue;
        const double x = (b.x0 + b.x1) / 2.0, y = (b.y0 + b.y1) / 2.0, s = (b.y1 - b.y0) / 8.0;
        const wg_bead tick[] = { { x - s, y, 8 }, { x - s / 3, y + 2 * s / 3, 8 }, { x + s, y - 2 * s / 3, 8 } };
        wg_neon_tube(c, b, tick, 3, 0, TG_UI_DOT_GREEN & 0xffffff);
    }
}

/* Where the page is between too far and too close; the green part is right. */
static void scale(tg_ui *ui, int x, int y, int distance_pct, uint32_t ink) {
    const double ideal = sqrt(TG_CALIBRATION_HEIGHT_MIN_PCT * TG_CALIBRATION_HEIGHT_MAX_PCT), per = HALF_W / log(FARTHEST);
    const double at = fmax(-HALF_W, fmin(HALF_W, log(distance_pct / 100.0) * per));
    const int good = (int)(log(TG_CALIBRATION_HEIGHT_MAX_PCT / ideal) * per), mid = tg_ui_line_height(ui, TG_FONT_SMALL) / 2;
    tg_ui_text(ui, TG_FONT_SMALL, x, y, "Too far", ink);
    x += tg_ui_text_width(ui, TG_FONT_SMALL, "Too far") + 20;
    tg_ui_rect(ui, x, y + mid - 5, SCALE_W, 10, 5, DIM);
    tg_ui_rect(ui, x + HALF_W - good, y + mid - 5, 2 * good, 10, 5, TG_UI_DOT_GREEN);
    tg_ui_rect(ui, x + HALF_W + (int)at - 5, y + mid - 16, 10, 32, 5, NEXT);
    tg_ui_text(ui, TG_FONT_SMALL, x + SCALE_W + 20, y, "Too close", ink);
}

/* How many parts are done, and what BACK does. */
static void foot(tg_ui *ui, int x, int right, int y, const wg_guide *g, uint32_t ink) {
    static const char back[] = "BACK  to tinkerglass";
    const int done = __builtin_popcount(g->seen), mid = tg_ui_line_height(ui, TG_FONT_SMALL) / 2;
    char count[24];
    for (int i = 0; i < WG_PARTS; i++) tg_ui_rect(ui, x + i * (PIP_W + 6), y + mid - PIP_H / 2, PIP_W, PIP_H, 5, i < done ? TG_UI_DOT_GREEN : DIM);
    wg_write(count, sizeof count, "%d of %d", done, WG_PARTS);
    tg_ui_text(ui, TG_FONT_SMALL, x + WG_PARTS * (PIP_W + 6) + 14, y, count, ink);
    tg_ui_text(ui, TG_FONT_SMALL, right - tg_ui_text_width(ui, TG_FONT_SMALL, back), y, back, tg_ui_color(ui, TG_PAL_MUTED));
}

void wg_guide_draw(tg_ui *ui, const wg_video *v, const wg_guide *g) {
    static uint8_t tiles[WG_TILES(TG_UI_W) * WG_TILES(TG_UI_H)];
    const wg_canvas c = { tg_ui_pixels(ui), tiles, TG_UI_W, TG_UI_H };
    const uint32_t ink = tg_ui_color(ui, TG_PAL_TEXT);
    /* at the picture's foot, or at its top while the next part is there */
    const int low = g->next / TG_CALIBRATION_PARTS_ACROSS == TG_CALIBRATION_PARTS_DOWN - 1;
    const int x = (TG_UI_W - CARD_W) / 2, y = low ? CARD_MARGIN : TG_UI_H - CARD_MARGIN - CARD_H, text = x + TEXT_X;
    memset(c.px, 0, (size_t)TG_UI_W * TG_UI_H * sizeof *c.px);
    if (g->todo >= 0) frames(ui, &c, v, g);
    tg_ui_rect(ui, x, y, CARD_W, CARD_H, ROUND, CARD);
    wg_drone_draw(&c, (wg_box){ x + 10, y + 5, x + DRONE_W, y + CARD_H - 5 }, g->todo);
    tg_ui_text(ui, TG_FONT_STRONG, text, y + TITLE_Y, wg_guide_text(g), ink);
    if (g->distance_pct) scale(ui, text, y + HINT_Y, g->distance_pct, ink);
    else tg_ui_text(ui, TG_FONT_SMALL, text, y + HINT_Y, hint(g), ink);
    foot(ui, text, x + CARD_W - EDGE, y + FOOT_Y, g, ink);
}

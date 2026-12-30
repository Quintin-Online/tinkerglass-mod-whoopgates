// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/calibrate.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "lens/fit.h"
#include "see/markers/pose.h"

#define LENS 6                  /* a lens's numbers: fx, fy, cx, cy, k1, k2 */
#define POSE 6
#define OTHER 80                /* the page is held another way when its corners moved by one such part of the picture */
/* The focal length may be off by this part of it. Simulated with a page slid over the picture nearly flat to the camera: of the lenses that were more than 10 %
 * wrong none was surer than 4.7 %; with the camera turned on the spot, as Calibrate lens asks for it, the lenses of three cameras were told in 4 to 6
 * pictures and were never less sure than 3 %. */
#define SURE 0.04

void wg_calibration_begin(wg_calibration *c, int w, int h) {
    memset(c, 0, sizeof *c);
    c->w = w;
    c->h = h;
    c->next = -1;
}

static void view_of(const wg_mark *marks, int n, wg_view *v) {
    v->n = 0;
    for (int i = 0; i < n; i++) {
        int k = marks[i].number - TG_CALIBRATION_FIRST;
        if (k < 0 || k >= WG_PAGE_MARKS || v->n == WG_PAGE_POINTS) continue;
        const int column = k % TG_CALIBRATION_COLUMNS, row = k / TG_CALIBRATION_COLUMNS;
        wg_mark_corners((column - (TG_CALIBRATION_COLUMNS - 1) / 2.0) * TG_CALIBRATION_PITCH_MM,
                        (row - (TG_CALIBRATION_ROWS - 1) / 2.0) * TG_CALIBRATION_PITCH_MM, TG_CALIBRATION_MARKER_MM, v->on_page + v->n);
        memcpy(v->pixel + v->n, marks[i].corner, sizeof marks[i].corner);
        v->n += 4;
    }
}

/* where the page's middle is in the picture, or would be: some of its markers may be outside. Least squares for a page
 * that is moved, turned and scaled. */
static void middle(const wg_view *v, double out[2]) {
    double page[2] = { 0, 0 }, pixel[2] = { 0, 0 }, along = 0, across = 0, all = 0;
    for (int i = 0; i < v->n; i++) for (int a = 0; a < 2; a++) {
        page[a] += v->on_page[i][a] / v->n;
        pixel[a] += v->pixel[i][a] / v->n;
    }
    for (int i = 0; i < v->n; i++) {
        double x = v->on_page[i][0] - page[0], y = v->on_page[i][1] - page[1], u = v->pixel[i][0] - pixel[0], w = v->pixel[i][1] - pixel[1];
        along += x * u + y * w;
        across += x * w - y * u;
        all += x * x + y * y;
    }
    out[0] = pixel[0] - (along * page[0] - across * page[1]) / all;
    out[1] = pixel[1] - (along * page[1] + across * page[0]) / all;
}

/* how far the page's corners moved between two pictures, by the markers both show: not every picture shows the same ones */
static double moved(const wg_view *a, const wg_view *b) {
    double by = 0;
    int both = 0;
    for (int i = 0; i < a->n; i += 4) for (int k = 0; k < b->n; k += 4) {
        if (a->on_page[i][0] != b->on_page[k][0] || a->on_page[i][1] != b->on_page[k][1]) continue;
        for (int j = 0; j < 4; j++, both++) by += hypot(b->pixel[k + j][0] - a->pixel[i + j][0], b->pixel[k + j][1] - a->pixel[i + j][1]);
    }
    return both ? by / both : INFINITY;
}

/* the page's height in the picture, from how much larger its markers are there */
static double height(const wg_view *v) {
    double sides = 0;
    for (int i = 0; i < v->n; i += 4) for (int k = 0; k < 4; k++)
        sides += hypot(v->pixel[i + k][0] - v->pixel[i + (k + 1) % 4][0], v->pixel[i + k][1] - v->pixel[i + (k + 1) % 4][1]);
    return sides / v->n / TG_CALIBRATION_MARKER_MM * TG_CALIBRATION_PITCH_MM * TG_CALIBRATION_ROWS;
}

/* The parts of the picture with one of the page's markers. */
static unsigned parts_of(const wg_calibration *c, const wg_view *v) {
    unsigned parts = 0;
    for (int i = 0; i < v->n; i += 4) {
        double x = 0, y = 0;
        for (int k = 0; k < 4; k++) { x += v->pixel[i + k][0] / 4; y += v->pixel[i + k][1] / 4; }
        int across = (int)(x * TG_CALIBRATION_PARTS_ACROSS / c->w), down = (int)(y * TG_CALIBRATION_PARTS_DOWN / c->h);
        parts |= 1u << (down * TG_CALIBRATION_PARTS_ACROSS + across);
    }
    return parts;
}

/* from the page's middle in the picture to that of a part */
static void to_part(const wg_calibration *c, const wg_view *v, int part, double by[2]) {
    const int column = part % TG_CALIBRATION_PARTS_ACROSS, row = part / TG_CALIBRATION_PARTS_ACROSS;
    double at[2];
    middle(v, at);
    by[0] = (column + 0.5) * c->w / TG_CALIBRATION_PARTS_ACROSS - at[0];
    by[1] = (row + 0.5) * c->h / TG_CALIBRATION_PARTS_DOWN - at[1];
}

/* Once the next part has been seen: the missing one nearest to the page. */
static void go_on(wg_calibration *c, const wg_view *v) {
    if (c->next >= 0 && !(c->seen >> c->next & 1)) return;
    double least = INFINITY, by[2];
    c->next = -1;
    for (int i = 0; i < WG_PARTS; i++) {
        to_part(c, v, i, by);
        if (c->seen >> i & 1 || hypot(by[0], by[1]) >= least) continue;
        least = hypot(by[0], by[1]);
        c->next = i;
    }
}

/* The way from the page to the next part. */
static int way(const wg_calibration *c, const wg_view *v) {
    static const int WAYS[2][2] = { { WG_LEFT, WG_RIGHT }, { WG_UP, WG_DOWN } };
    double by[2];
    to_part(c, v, c->next, by);
    const int axis = fabs(by[1]) > fabs(by[0]);
    return WAYS[axis][by[axis] > 0];
}

/* What is wrong with the page as it is held, or TAKEN when nothing is. */
static int wrong(wg_calibration *c, const wg_view *v) {
    if (!v->n) return WG_SHOW_PAGE;
    const double high = height(v) * 100 / c->h;
    /* twice as far away is half as high, through any lens; in fives, for a text that stands still */
    c->distance_pct = (int)lrint(high / sqrt(TG_CALIBRATION_HEIGHT_MIN_PCT * TG_CALIBRATION_HEIGHT_MAX_PCT) * 20) * 5;
    if (high > TG_CALIBRATION_HEIGHT_MAX_PCT) return WG_FURTHER;
    if (high < TG_CALIBRATION_HEIGHT_MIN_PCT) return WG_CLOSER;       /* before all that needs more markers read */
    return v->n < TG_CALIBRATION_MARKS_MIN * 4 ? WG_SHOW_PAGE : WG_TAKEN;
}

int wg_calibration_see(wg_calibration *c, const wg_mark *marks, int n, int64_t ms) {
    wg_view v;
    view_of(marks, n, &v);
    int slow = moved(&c->last, &v) * 1080 / c->h <= TG_CALIBRATION_MOVE_PX + TG_CALIBRATION_MOVE_PX_S * (double)(ms - c->last_ms) / 1000;
    c->last = v;
    c->last_ms = ms;
    if (v.n) go_on(c, &v);
    int todo = wrong(c, &v);
    if (todo != WG_TAKEN) return todo;
    unsigned parts = parts_of(c, &v);
    if (c->seen == WG_ALL_PARTS) {
        if (c->n == WG_VIEWS || moved(&c->kept[c->n - 1], &v) * OTHER < c->h) return WG_TILT;
    } else if (!(parts & ~c->seen)) return way(c, &v);
    if (!slow) return WG_SLOWER;
    c->seen |= parts;
    go_on(c, &v);
    c->kept[c->n++] = v;
    return WG_TAKEN;
}

static wg_lens lens_of(const double *p) { return (wg_lens){ p[0], p[1], p[2], p[3], p[4], p[5] }; }

static void errors(const double *p, double *e, const void *about) {
    const wg_calibration *c = about;
    const wg_lens l = lens_of(p);
    p += LENS;
    for (int v = 0; v < c->n; e += (ptrdiff_t)2 * c->kept[v].n, v++, p += POSE) {
        const wg_pose pose = wg_pose_of(p);
        wg_pose_errors(&l, &pose, c->kept[v].on_page, c->kept[v].pixel, c->kept[v].n, e);
    }
}

/* the pages' poses through a guessed lens; how badly they fit, or -1 */
static double guess(const wg_calibration *c, const wg_lens *l, double *p) {
    double sum = 0;
    memcpy(p, &l->fx, sizeof *p * LENS);
    for (int v = 0; v < c->n; v++) {
        wg_pose pose[2];
        double e[2];
        if (wg_pose_find(l, c->kept[v].on_page, c->kept[v].pixel, c->kept[v].n, pose, e) < 0) return -1;
        memcpy(p + LENS + (ptrdiff_t)v * POSE, pose[0].turn, sizeof pose->turn);
        memcpy(p + LENS + (ptrdiff_t)v * POSE + 3, pose[0].at, sizeof pose->at);
        sum += e[0] * e[0];
    }
    return sum;
}

int wg_calibration_lens(const wg_calibration *c, wg_lens *out, wg_fitted *how) {
    enum { N = LENS + WG_VIEWS * POSE };
    double p[N], best[N], spread[N], least = -1;
    int m = 0;
    *how = (wg_fitted){ -1, -1 };
    if (c->seen != WG_ALL_PARTS) return -1;
    for (int v = 0; v < c->n; v++) m += 2 * c->kept[v].n;
    for (int wide = 80; wide <= 170; wide += 15) {           /* degrees from corner to corner */
        double f = hypot(c->w, c->h) / (wide * M_PI / 180), bad = guess(c, &(wg_lens){ f, f, c->w / 2.0, c->h / 2.0, 0, 0 }, p);
        if (bad < 0 || (least >= 0 && bad >= least)) continue;
        least = bad;
        memcpy(best, p, sizeof p);
    }
    if (least < 0) return -1;
    how->error = wg_fit(best, LENS + c->n * POSE, m, errors, c, spread) * M_SQRT2;      /* of a corner, not of its x or y */
    if (!(how->error >= 0) || !(best[0] > 0 && best[1] > 0)) return -1;
    how->unsure = fmax(spread[0] / best[0], spread[1] / best[1]);
    if (how->error > TG_CALIBRATION_ERROR_MAX_PERMILLE * c->h / 1000 || !(how->unsure <= SURE)) return -1;
    *out = lens_of(best);
    return 0;
}

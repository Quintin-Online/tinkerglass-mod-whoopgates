// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screens/lens/drone.h"

#include <math.h>

#include "draw/neon.h"
#include "lens/calibrate.h"
#include "see/markers/pose.h"

/* The drone's axes, from its middle: x right, y down, z ahead; about mm. */
#define PIECES 24               /* in a circle */
#define ROTOR 23.0
#define BLADES 3
#define DUCT 9.0                /* a rotor's duct: so high */
#define ARM 26.0                /* a rotor's middle: so far aside, and ahead or behind */
#define PAGE 125.0              /* so far ahead */
#define PAGE_W 34.0             /* half of it */
#define PAGE_H 46.0
#define ROUND 78.0              /* a turn's arrow */
#define HEAD 16.0               /* an arrow's */
#define THIN 0.9
#define THICK 3.2
#define TURNED 0.4              /* the drone is drawn turned by so much already, radians */
#define BLUE 0x3ca0ff
#define WHITE 0xe8eef0
#define GREEN 0x14e63c
#define PAPER 0x56686e          /* dim: the arrow crosses it */
#define HIGH 200.0              /* the picture's height */
#define WIDE 260.0
#define AWAY 600.0

/* at: where the things drawn next are; mm: pixels there */
typedef struct { const wg_canvas *c; wg_box within; wg_lens lens; double mm; wg_pose at; } scene;
typedef double point[3];

/* The line through points, seen from behind the drone, from above and a little from the side. */
static void line(const scene *s, const point *at, int n, int closed, double thick, uint32_t rgb) {
    static const wg_pose eye = { { 0.594, -0.339, -0.105 }, { 0, 14, AWAY } };
    wg_bead bead[PIECES + 1];
    for (int i = 0; i < n; i++) {
        double there[3], seen[3], px[2];
        wg_pose_point(&s->at, at[i], there);
        wg_pose_point(&eye, there, seen);
        wg_lens_pixel(&s->lens, seen, px);
        bead[i] = (wg_bead){ px[0], px[1], thick * s->mm };
    }
    wg_neon_tube(s->c, s->within, bead, n, closed, rgb);
}

/* a circle lying flat */
static void ring(const scene *s, double x, double y, double z, double r, uint32_t rgb) {
    point at[PIECES];
    for (int i = 0; i < PIECES; i++) {
        const double a = 2 * M_PI * i / PIECES;
        at[i][0] = x + r * cos(a);
        at[i][1] = y;
        at[i][2] = z + r * sin(a);
    }
    line(s, at, PIECES, 1, THIN, rgb);
}

static void drone(const scene *s) {
    for (int i = 0; i < 4; i++) {
        const double x = i % 2 ? ARM : -ARM, z = i / 2 ? ARM : -ARM;
        ring(s, x, -DUCT / 2, z, ROTOR, BLUE);
        ring(s, x, DUCT / 2, z, ROTOR, BLUE);
        for (int k = 0; k < BLADES; k++) {
            const double a = 2 * M_PI * k / BLADES + i;
            line(s, (point[]){ { x, 0, z }, { x + 0.8 * ROTOR * cos(a), 0, z + 0.8 * ROTOR * sin(a) } }, 2, 0, 1.8, WHITE);
        }
    }
    const point top = { 0, -20, 4 }, low[4] = { { -11, -2, 22 }, { 11, -2, 22 }, { 11, -2, -18 }, { -11, -2, -18 } };
    line(s, low, 4, 1, THIN, WHITE);                    /* the canopy */
    for (int i = 0; i < 4; i++) line(s, (point[]){ { top[0], top[1], top[2] }, { low[i][0], low[i][1], low[i][2] } }, 2, 0, THIN, WHITE);
    line(s, (point[]){ { 0, -9, 20 }, { 0, -9, 27 } }, 2, 0, 4, WHITE);        /* the camera */
}

static void page(const scene *s) {
    line(s, (point[]){ { -PAGE_W, -PAGE_H, PAGE }, { PAGE_W, -PAGE_H, PAGE }, { PAGE_W, PAGE_H, PAGE }, { -PAGE_W, PAGE_H, PAGE } }, 4, 1, THIN, PAPER);
    for (int i = 0; i < TG_CALIBRATION_ROWS * TG_CALIBRATION_COLUMNS; i++) {
        const int column = i % TG_CALIBRATION_COLUMNS, row = i / TG_CALIBRATION_COLUMNS;
        const double x = (column - (TG_CALIBRATION_COLUMNS - 1) / 2.0) * 15, y = (row - (TG_CALIBRATION_ROWS - 1) / 2.0) * 15;
        line(s, (point[]){ { x - 2, y, PAGE }, { x + 2, y, PAGE } }, 2, 0, 2.5, PAPER);
    }
}

/* flat: a direction across the arrow, in which its head opens */
static void arrow(const scene *s, const point *at, int n, const point flat) {
    const double *tip = at[n - 1], *before = at[n - 2];
    double back[3], length = 0;
    point head[3];
    for (int k = 0; k < 3; k++) length += (before[k] - tip[k]) * (before[k] - tip[k]);
    for (int k = 0; k < 3; k++) back[k] = (before[k] - tip[k]) / sqrt(length);
    for (int k = 0; k < 3; k++) {
        head[0][k] = tip[k] + HEAD * (back[k] + 0.7 * flat[k]);
        head[1][k] = tip[k];
        head[2][k] = tip[k] + HEAD * (back[k] - 0.7 * flat[k]);
    }
    line(s, at, n, 0, THICK, GREEN);
    line(s, head, 3, 0, THICK, GREEN);
}

/* The nose turns: right and up are 1, left and down -1. */
static wg_pose turn(const scene *s, int right, int up) {
    enum { N = 13 };
    const double from = -0.2, to = up ? 0.6 : 1.1;        /* a steeper arrow would point at who sees it */
    point at[N];
    for (int i = 0; i < N; i++) {
        const double a = from + (to - from) * i / (N - 1);
        at[i][0] = right * ROUND * sin(a);
        at[i][1] = -up * ROUND * sin(a);
        at[i][2] = ROUND * cos(a);
    }
    arrow(s, at, N, up ? (point){ 1, 0, 0 } : (point){ right * sin(to), 0, cos(to) });
    return (wg_pose){ { up * TURNED, right * TURNED, 0 }, { 0, 0, 0 } };
}

static const wg_pose LEVEL = { { 0, 0, 0 }, { 0, 0, 0 } };    /* in its place */

static wg_pose straight(const scene *s, double from, double to) {
    arrow(s, (point[]){ { 0, 0, from }, { 0, 0, to } }, 2, (point){ 1, 0, 0 });
    return LEVEL;
}

/* to the side, and turned back to the page */
static wg_pose aside(const scene *s) {
    arrow(s, (point[]){ { -70, 0, 0 }, { 0, 0, 0 } }, 2, (point){ 0, 0, 1 });
    return (wg_pose){ { 0, -TURNED, 0 }, { 60, 0, 0 } };
}

/* The way it is to be moved, drawn; where the drone is then. */
static wg_pose way(const scene *s, int todo) {
    switch (todo) {
    case WG_CLOSER: return straight(s, 55, 105);
    case WG_FURTHER: return straight(s, -55, -95);
    case WG_LEFT: return turn(s, 1, 0);
    case WG_RIGHT: return turn(s, -1, 0);
    case WG_UP: return turn(s, 0, -1);
    case WG_DOWN: return turn(s, 0, 1);
    case WG_TILT: return aside(s);
    default: return LEVEL;
    }
}

void wg_drone_draw(const wg_canvas *c, wg_box within, int todo) {
    const double w = within.x1 - within.x0, h = within.y1 - within.y0, mm = fmin(w / WIDE, h / HIGH);
    scene s = { c, within, { mm * AWAY, mm * AWAY, within.x0 + w / 2, within.y0 + h / 2, 0, 0 }, mm, LEVEL };
    page(&s);
    s.at = way(&s, todo);
    drone(&s);
}

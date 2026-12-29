// Host driver for how the camera turned (src/see/swing): one command per line on stdin, numbers separated by blanks, one
// answer line per command. The pictures are of a made-up room, a brightness for every direction. SPDX-License-Identifier: AGPL-3.0-or-later
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../camera/noise.h"
#include "lens/equations.h"
#include "see/markers/pose.h"
#include "see/picture/small.h"
#include "see/swing/align.h"
#include "see/swing/cells.h"
#include "see/swing/still.h"
#include "see/swing/swing.h"

#define CELL 32                 /* pixels: the fine cells */
#define EXPOSED 5               /* moments of a smeared picture */

static double num[8192];
static int count;
static char *files[2];          /* a command's words after its numbers */
static const wg_lens LENS = { 700, 700, 720, 540, 0.05, -0.03 };          /* of a picture of 1440 x 1080 */

static double fine = 1;         /* how much finer the room is */
static double room(const double at[3]) {
    const double d[3] = { fine * at[0], fine * at[1], fine * at[2] };
    return 120 + 35 * sin(5 * d[0] + 1) * cos(4 * d[1]) + 25 * sin(7 * d[1] + 3 * d[2]) + 20 * cos(9 * d[0] - 4 * d[2] + 2 * d[1]);
}

/* The room at a pixel, once the camera has turned: turn is what that does to a point seen from it. */
static double seen(const wg_lens *l, double x, double y, const double turn[3]) {
    const double back[3] = { -turn[0], -turn[1], -turn[2] };
    double ray[3], d[3];
    if (wg_lens_ray(l, (double[2]){ x, y }, ray) < 0) return 0;
    wg_turn(back, ray, d);
    return room(d);
}

/* two turns: the second and then the first as one, its size, and how far a point is from where the two bring it one after the other, at most */
static void on_after(void) {
    double both[3], most = 0;
    wg_turn_after(num, num + 3, both);
    for (int k = 0; k < 3; k++) {
        double first[3], one[3], other[3];
        const double p[3] = { k == 0, k == 1, k == 2 };
        wg_turn(num + 3, p, first);
        wg_turn(num, first, one);
        wg_turn(both, p, other);
        for (int i = 0; i < 3; i++) most = fmax(most, fabs(one[i] - other[i]));
    }
    printf("%.6f %.6f %.6f %.6f %.9f", both[0], both[1], both[2], wg_turn_size(both), most);
}

/* n, n rows of n, the right sides: the answers */
static void on_equations(void) {
    const int n = (int)num[0];
    double *a = num + 1, *b = a + n * n;
    if (wg_equations_split(a, n) < 0) { printf("none"); return; }
    wg_equations_solve(a, n, b);
    for (int i = 0; i < n; i++) printf("%s%.9f", i ? " " : "", b[i]);
}

/* lens, a small turn: how far a cell's ray leads beside it at most, how far that turn moves a cell otherwise than it says, cells; how many have no ray */
static void on_cells(void) {
    const wg_lens l = { num[0], num[1], num[2], num[3], num[4], num[5] };
    const double e = num[6];
    static wg_cells c;
    double beside = 0, other = 0;
    int none = 0;
    wg_cells_begin(&c, &l, WG_CELLS_W, WG_CELLS_H, CELL);
    for (int i = 0; i < WG_CELLS; i++) {
        const double x = i % WG_CELLS_W, y = i / WG_CELLS_W;
        float u, v;
        if (!wg_cells_seen(&c, i)) { none++; continue; }
        wg_cells_place(&c, c.ray[i][0], c.ray[i][1], c.ray[i][2], &u, &v);
        beside = fmax(beside, hypot(u - x, v - y));
        for (int k = 0; k < 3; k++) {
            double d[3], px[2];
            wg_turn((double[3]){ k == 0 ? e : 0, k == 1 ? e : 0, k == 2 ? e : 0 }, (double[3]){ c.ray[i][0], c.ray[i][1], c.ray[i][2] }, d);
            wg_lens_pixel(&l, d, px);
            other = fmax(other, hypot(px[0] / CELL - 0.5 - x - e * c.way[i][k][0], px[1] / CELL - 0.5 - y - e * c.way[i][k][1]));
        }
    }
    printf("%.4f %.4f %d", beside, other, none);
}

/* from_w, w, h, the numbers: four to one */
static void on_coarser(void) {
    float from[256], to[64];
    const int w = (int)num[1], h = (int)num[2];
    for (int i = 0; i < count - 3; i++) from[i] = (float)num[3 + i];
    wg_cells_coarser(from, (int)num[0], to, w, h);
    for (int i = 0; i < w * h; i++) printf("%s%g", i ? " " : "", to[i]);
}

/* So many pictures of stripes that move so many cells each, before a text of 80 grey levels, in so many of them (0: all): what is taken to stand still at the text, how much that counts,
 * the most that is elsewhere, the way so far, and what is taken to stand still two rows below the text */
static void on_still(void) {
    enum { ROW = 10, FROM = 20, TO = 25, CLEAR = 4 };
    static wg_still s;
    static float px[WG_CELLS];
    double other = 0;
    wg_still_begin(&s, WG_CELLS_W, WG_CELLS_H);
    for (int n = 0; n < (int)num[0]; n++) {
        for (int i = 0; i < WG_CELLS; i++) {
            const int x = i % WG_CELLS_W, y = i / WG_CELLS_W;
            px[i] = (float)(100 + 30 * sin((x + n * num[1]) * 0.7) * cos(y * 0.5) + (y == ROW && x >= FROM && x < TO && (num[2] <= 0 || n < num[2]) ? 80 : 0)) - s.still[i];
        }
        wg_still_learn(&s, px, num[1]);
    }
    for (int i = 0; i < WG_CELLS; i++) if (abs(i / WG_CELLS_W - ROW) > CLEAR) other = fmax(other, fabs(s.still[i]));
    const int text = ROW * WG_CELLS_W + (FROM + TO) / 2;
    printf("%.3f %.3f %.3f %.3f %.3f", s.still[text], s.counts[text], other, s.way, s.still[text + 2 * WG_CELLS_W]);
}

/* One picture through a lens so many pixels a radian wide: how many of its cells look further out than so many radians, and how far off the turn found is there, when only they count, radians */
static void on_far(void) {
    static wg_cells c;
    static float old[WG_CELLS], now[WG_CELLS], counts[WG_CELLS];
    const wg_lens l = { num[0], num[0], 720, 540, 0, 0 };
    int n = 0;
    wg_cells_begin(&c, &l, WG_CELLS_W, WG_CELLS_H, CELL);
    for (int i = 0; i < WG_CELLS; i++) {
        const double x = (i % WG_CELLS_W + 0.5) * CELL, y = (i / WG_CELLS_W + 0.5) * CELL;
        old[i] = (float)seen(&l, x, y, (double[3]){ 0 });
        now[i] = (float)seen(&l, x, y, num + 2);
        counts[i] = wg_cells_seen(&c, i) && c.ray[i][2] < cos(num[1]);
        n += counts[i] > 0;
    }
    wg_match is;
    double turn[3] = { 0 };
    if (wg_align(&(wg_pair){ &c, old, now, counts }, turn, &is) < 0) printf("none");
    else printf("%d %.6f", n, sqrt(pow(turn[0] - num[2], 2) + pow(turn[1] - num[3], 2) + pow(turn[2] - num[4], 2)));
}

/* The turn between two pictures; gain and lift of the second; so many columns of it covered by something bright; the guess; 1: both of one colour, 2: a lens that sees nothing; noise on both, grey levels, and its seed; the contrast of all that, 1: the room's own; how much the covered cells count, and the others. The turn found, how much does not fit, how sure */
static void on_align(void) {
    static wg_cells c;
    static float old[WG_CELLS], now[WG_CELLS], counts[WG_CELLS];
    unsigned seed = (unsigned)num[11];
    wg_cells_begin(&c, &LENS, WG_CELLS_W, WG_CELLS_H, CELL);
    for (int i = 0; i < WG_CELLS; i++) {
        const double x = (i % WG_CELLS_W + 0.5) * CELL, y = (i / WG_CELLS_W + 0.5) * CELL;
        old[i] = num[9] > 0 ? 90 : (float)seen(&LENS, x, y, (double[3]){ 0 });
        now[i] = num[9] > 0 ? 90 : (float)(seen(&LENS, x, y, num) * num[3] + num[4]);
        if (i % WG_CELLS_W >= WG_CELLS_W - (int)num[5]) now[i] = 250;
        if (num[10] > 0) { old[i] += (float)(num[10] * gauss(&seed)); now[i] += (float)(num[10] * gauss(&seed)); }
        old[i] = (float)(100 + (old[i] - 100) * num[12]);
        now[i] = (float)(100 + (now[i] - 100) * num[12]);
        if (num[9] > 1) c.ray[i][2] = -2;
        counts[i] = (float)(i % WG_CELLS_W >= WG_CELLS_W - (int)num[5] ? num[13] : num[14]);
    }
    wg_match is;
    double turn[3] = { num[6], num[7], num[8] };
    if (wg_align(&(wg_pair){ &c, old, now, counts }, turn, &is) < 0) printf("none");
    else printf("%.6f %.6f %.6f %.4f %.6f", turn[0], turn[1], turn[2], is.off, is.sure);
}

static wg_swing swing;
static wg_lens lens;            /* the same camera's for the picture's size */
static int step, rows;
/* w, h, how much finer the room is, and wider than high its lens (0: as it is) */
static void on_begin(void) {
    const double by = num[0] / 2 / LENS.cx;
    lens = (wg_lens){ LENS.fx * by * (num[3] > 0 ? num[3] : 1), LENS.fy * by, num[0] / 2, num[1] / 2, LENS.k1, LENS.k2 };
    step = wg_small_step((int)num[0], (int)num[1], &rows);
    fine = num[2] > 0 ? num[2] : 1;
    wg_swing_begin(&swing, &lens, (int)num[0], (int)num[1]);
}

/* The texts of a flight controller: signs in two rows and a corner, on every picture at the same place. */
static int is_text(int x, int y) { return ((y > 50 && y < 56) || (y > 8 && y < 13 && x < 30) || (x > 70 && y > 30 && y < 45)) && (x * 7 + y * 13) % 5 < 2; }

static void tell(const uint8_t *small) {
    double turn[3];
    if (wg_swing_see(&swing, small, num[0], turn) < 0) printf("unknown");
    else printf("%.6f %.6f %.6f", turn[0], turn[1], turn[2]);
}

/* ms since the last picture; how the camera has turned since the first one, and further while the picture is taken; noise, grey levels; how much brighter the texts are; gain; so many of the 90 columns covered by something bright */
static void on_see(void) {
    static uint8_t small[WG_SMALL_W * WG_SMALL_H];
    static unsigned seed = 1;
    for (int i = 0; i < WG_SMALL_W * rows; i++) {
        const int x = i % WG_SMALL_W, y = i / WG_SMALL_W;
        double sum = 0;
        for (int e = 0; e < EXPOSED; e++) {
            const double part = (double)e / (EXPOSED - 1);
            sum += seen(&lens, (x + 0.5) * step, (y + 0.5) * step, (double[3]){ num[1] + part * num[4], num[2] + part * num[5], num[3] + part * num[6] }) / EXPOSED;
        }
        const double lit = sum * num[9] + num[7] * gauss(&seed) + (is_text(x, y) ? num[8] : 0);
        small[i] = x >= WG_SMALL_W - (int)num[10] ? 250 : (uint8_t)fmin(fmax(lit, 0), 255);
    }
    tell(small);
}

/* ms; one grey, or 0 for a picture of quite something else */
static void on_other(void) {
    static uint8_t small[WG_SMALL_W * WG_SMALL_H];
    for (int i = 0; i < WG_SMALL_W * WG_SMALL_H; i++) small[i] = num[1] > 0 ? (uint8_t)num[1] : (uint8_t)((unsigned)i * 7919u % 251);
    tell(small);
}

/* Pixels a radian of an ideal lens, how far the camera turned to the side; a file, a picture of 1440 x 1080 with a sheet before nothing, or -; the file to write: the room, in squares of four pixels, with that sheet before it */
static void on_room(void) {
    enum { W = 1440, H = 1080, SIDE = 4, NOTHING = 110 };        /* view.c's room */
    static uint8_t px[W * H], sheet[W * H];
    const wg_lens l = { num[0], num[0], W / 2.0, H / 2.0, 0, 0 };
    FILE *in = fopen(files[0], "r"), *out = fopen(files[1], "w");
    memset(sheet, NOTHING, sizeof sheet);
    if (in && fread(sheet, W, H, in) != H) printf("short ");
    if (in) fclose(in);
    fine = 1;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        if (y % SIDE) px[y * W + x] = px[(y - 1) * W + x];
        else if (x % SIDE) px[y * W + x] = px[y * W + x - 1];
        else px[y * W + x] = (uint8_t)seen(&l, x + SIDE / 2.0, y + SIDE / 2.0, (double[3]){ 0, num[1], 0 });
    }
    for (int i = 0; i < W * H; i++) if (sheet[i] != NOTHING) px[i] = sheet[i];
    fwrite(px, W, H, out);
    printf("%d", fclose(out));
}

/* w, h: the step and the rows */
static void on_step(void) { printf("%d", wg_small_step((int)num[0], (int)num[1], &rows)); printf(" %d", rows); }

/* w, h, stride; every pixel is its column's hundredth plus its row's tenth: the means of the first row's ends and of the last row's, and one more of the first row */
static void on_small(void) {
    const int w = (int)num[0], h = (int)num[1], stride = (int)num[2];
    static uint8_t small[WG_SMALL_W * WG_SMALL_H];
    uint8_t *px = malloc((size_t)stride * (size_t)h);
    memset(px, 255, (size_t)stride * (size_t)h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) px[y * stride + x] = (uint8_t)(x / 100 + y / 10);
    wg_small(px, stride, w, h, small);
    wg_small_step(w, h, &rows);
    printf("%d %d %d %d %d", small[0], small[WG_SMALL_W - 1], small[(rows - 1) * WG_SMALL_W], small[rows * WG_SMALL_W - 1], small[(int)num[3]]);
    free(px);
}

static const struct { const char *name; void (*on)(void); } commands[] = {
    { "after", on_after }, { "equations", on_equations }, { "cells", on_cells }, { "coarser", on_coarser }, { "still", on_still }, { "align", on_align }, { "far", on_far },
    { "begin", on_begin }, { "see", on_see }, { "other", on_other }, { "step", on_step }, { "room", on_room }, { "small", on_small },
};

int main(void) {
    static char line[65536];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        char *rest = line, *cmd = strsep(&rest, "\t"), *numbers = strsep(&rest, "\t");
        memset(num, 0, sizeof num);
        count = 0;
        for (char *t; (t = strsep(&numbers, " "));) if (*t) num[count++] = atof(t);
        for (int i = 0; i < 2; i++) files[i] = rest ? strsep(&rest, "\t") : "";
        for (size_t i = 0; i < sizeof commands / sizeof *commands; i++) if (!strcmp(commands[i].name, cmd)) commands[i].on();
        puts("");
        fflush(stdout);
    }
    return 0;
}

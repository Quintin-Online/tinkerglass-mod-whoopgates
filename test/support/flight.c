// Host driver for the flight tests: one command per line on stdin, numbers separated by blanks, one answer
// line per command. SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <malloc.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

#include "../camera/noise.h"
#include "../camera/view.h"
#include "fly/display/layer/ar.h"
#include "fly/follow/flight.h"
#include "fly/follow/follow.h"
#include "fly/follow/turning.h"
#include "fly/follow/window.h"
#include "draw/letter.h"
#include "draw/neon.h"
#include "draw/box.h"
#include "draw/text.h"
#include "fly/display/drawn/countdown.h"
#include "fly/display/drawn/heading.h"
#include "fly/display/drawn/numbers.h"
#include "fly/display/drawn/places.h"
#include "fly/display/overlay.h"
#include "fly/display/drawn/tubes.h"
#include "fly/run/clock.h"
#include "fly/run/cost.h"
#include "fly/run/others.h"
#include "fly/run/pace.h"
#include "fly/run/racing.h"
#include "fly/run/status.h"
#include "fly/display/layer/pane.h"
#include "fly/follow/search.h"
#include "draw/shape.h"
#include "draw/stamp.h"
#include "fly/run/switch.h"
#include "fly/follow/track.h"
#include "lens/calibrate.h"
#include "lens/fit.h"
#include "lens/flown.h"
#include "lens/keep.h"
#include "log/long_line.h"
#include "log/log.h"
#include "print/tag.h"
#include "race/board.h"
#include "race/laps/laps.h"
#include "race/passes/line.h"
#include "race/passes/pass.h"
#include "race/passes/path.h"
#include "race/games/chase.h"
#include "race/games/play.h"
#include "race/games/records.h"
#include "race/games/scene.h"
#include "race/games/timed.h"
#include "race/race.h"
#include "race/track/message.h"
#include "race/track/route.h"
#include "race/track/saved.h"
#include "race/passes/trail.h"
#include "screens/shared/menu.h"
#include "screens/lens/drone.h"
#include "screens/lens/guide.h"
#include "screens/gates/preview.h"
#include "see/markers/find.h"
#include "see/picture/panel.h"
#include "see/markers/pose.h"
#include "see/picture/half.h"
#include "see/picture/memory.h"
#include "see/picture/small.h"
#include "see/picture/torn.h"
#include "see/swing/swing.h"
#include "text/number.h"
#include "text/write.h"
#include "tg_whoopgates_contract.h"
#include "tgc.h"

static double num[64];           /* the last numbers read */
#define WORDS 6
static char *words[WORDS];

/* the numbers of a command after its words */
static int numbers(char *s) {
    int n = 0;
    memset(num, 0, sizeof num);
    for (char *t; n < 64 && (t = strsep(&s, " "));) if (*t) num[n++] = atof(t);
    return n;
}
static void say(const double *v, int n) { for (int i = 0; i < n; i++) printf("%s%.6f", i ? " " : "", v[i]); }

static char *whole(const char *path) {
    static char text[2][65536];
    static int turn;
    char *t = text[turn ^= 1];
    FILE *f = fopen(path, "r");
    size_t n = f ? fread(t, 1, sizeof text[0] - 1, f) : 0;
    if (f) fclose(f);
    t[n] = 0;
    return t;
}

static wg_lens lens(const double *v) { return (wg_lens){ v[0], v[1], v[2], v[3], v[4], v[5] }; }

/* a line through points with errors, for wg_fit: y = p0 + p1 x */
static void line_errors(const double *p, double *e, const void *about) {
    const double *xy = about;
    for (int i = 0; i < 4; i++) e[i] = p[0] + p[1] * xy[2 * i] - xy[2 * i + 1];
}

/* the calibration page seen through a lens in a pose, with noise on its corners */
static int page_marks(const wg_lens *l, const wg_pose *p, double noise, unsigned *seed, wg_mark *out) {
    for (int i = 0; i < WG_PAGE_MARKS; i++) {
        double at[4][2];
        out[i].number = TG_CALIBRATION_FIRST + i;
        wg_mark_corners((i % TG_CALIBRATION_COLUMNS - (TG_CALIBRATION_COLUMNS - 1) / 2.0) * TG_CALIBRATION_PITCH_MM,
                        (i / TG_CALIBRATION_COLUMNS - (TG_CALIBRATION_ROWS - 1) / 2.0) * TG_CALIBRATION_PITCH_MM, TG_CALIBRATION_MARKER_MM, at);
        for (int k = 0; k < 4; k++) {
            double point[3];
            wg_pose_point(p, (double[3]){ at[k][0], at[k][1], 0 }, point);
            wg_lens_pixel(l, point, out[i].corner[k]);
            for (int a = 0; a < 2; a++) out[i].corner[k][a] += noise * gauss(seed);
        }
    }
    return WG_PAGE_MARKS;
}

/* The calibration page as the lens shows it, 2 x 2 rays a pixel. */
static void page_picture(int w, int h, const double *with, const double *at, const char *path) {
    wg_lens l = lens(with);
    wg_pose p = wg_pose_of(at);
    const double cell = TG_CALIBRATION_MARKER_MM / (double)WG_TAG_CELLS, half[2] = { VIEW_PAPER_W / 2, VIEW_PAPER_H / 2 };
    double across[3], down[3], away[3], x0 = w, x1 = 0, y0 = h, y1 = 0;
    wg_turn(p.turn, (double[3]){ 1, 0, 0 }, across);
    wg_turn(p.turn, (double[3]){ 0, 1, 0 }, down);
    wg_turn(p.turn, (double[3]){ 0, 0, 1 }, away);
    for (int i = 0; i < 40; i++) {              /* round the page's edge: only those pixels are worked out */
        double t = i % 10 / 5.0 - 1, side[4][2] = { { t, -1 }, { t, 1 }, { -1, t }, { 1, t } }, point[3], px[2];
        wg_pose_point(&p, (double[3]){ side[i / 10][0] * half[0], side[i / 10][1] * half[1], 0 }, point);
        wg_lens_pixel(&l, point, px);
        x0 = fmin(x0, px[0]); x1 = fmax(x1, px[0]);
        y0 = fmin(y0, px[1]); y1 = fmax(y1, px[1]);
    }
    uint8_t *lum = malloc((size_t)w * (size_t)h);
    memset(lum, 110, (size_t)w * (size_t)h);
    for (int y = (int)fmax(y0 - 2, 0); y < h && y < y1 + 2; y++) for (int x = (int)fmax(x0 - 2, 0); x < w && x < x1 + 2; x++) {
        double sum = 0;
        for (int s = 0; s < 4; s++) {
            double px[2] = { x - 0.25 + s % 2 * 0.5, y - 0.25 + s / 2 * 0.5 }, ray[3] = { 0, 0, -1 }, u = 0, v = 0, facing, far;
            int on = wg_lens_ray(&l, px, ray) == 0;
            facing = ray[0] * away[0] + ray[1] * away[1] + ray[2] * away[2];
            far = (p.at[0] * away[0] + p.at[1] * away[1] + p.at[2] * away[2]) / facing;
            for (int k = 0; k < 3; k++) { u += (far * ray[k] - p.at[k]) * across[k]; v += (far * ray[k] - p.at[k]) * down[k]; }
            if (!on || !(far > 0) || fabs(u) > half[0] || fabs(v) > half[1]) { sum += 110; continue; }
            double gx = u / TG_CALIBRATION_PITCH_MM + TG_CALIBRATION_COLUMNS / 2.0, gy = v / TG_CALIBRATION_PITCH_MM + TG_CALIBRATION_ROWS / 2.0;
            int c = (int)floor(gx), r = (int)floor(gy), ink = 1;
            if (c >= 0 && r >= 0 && c < TG_CALIBRATION_COLUMNS && r < TG_CALIBRATION_ROWS) {
                int i = (int)floor((gx - c - 0.5) * TG_CALIBRATION_PITCH_MM / cell + WG_TAG_CELLS / 2.0), j = (int)floor((gy - r - 0.5) * TG_CALIBRATION_PITCH_MM / cell + WG_TAG_CELLS / 2.0);
                if (i >= 0 && j >= 0 && i < WG_TAG_CELLS && j < WG_TAG_CELLS) ink = !wg_tag_black(TG_CALIBRATION_FIRST + r * TG_CALIBRATION_COLUMNS + c, j, i);
            }
            sum += ink ? 200 : 40;
        }
        lum[y * w + x] = (uint8_t)(sum / 4);
    }
    FILE *out = fopen(path, "w");
    fwrite(lum, 1, (size_t)w * (size_t)h, out);
    fclose(out);
    free(lum);
}

/* The markers in a part of the picture in a file. */
static int find_in(int w, int h, wg_box b, const char *file, wg_mark *out, int max) {
    uint8_t *px = malloc((size_t)w * (size_t)h);
    FILE *in = fopen(file, "r");
    wg_finder *finder = wg_finder_open(1);
    int n = 0;
    if (px && in && finder && fread(px, (size_t)w, (size_t)h, in) == (size_t)h) n = wg_find(finder, px + b.y0 * w + b.x0, b.x1 - b.x0, b.y1 - b.y0, w, out, max);
    if (finder) wg_finder_close(finder);
    if (in) fclose(in);
    free(px);
    return n;
}

/* what the commands work on, from one to the next */
static wg_flight flight;
static wg_canvas canvas;
static wg_cost cost = { .debug = 1 };
static wg_pane *pane;
static wg_calibration cal;
static wg_track track;
static unsigned seed = 1;

/* lens, point */
static void on_pixel(void) {
    wg_lens l = lens(num);
    double px[2];
    wg_lens_pixel(&l, num + 6, px);
    say(px, 2);
}

/* lens, pixel */
static void on_ray(void) {
    wg_lens l = lens(num);
    double r[3];
    if (wg_lens_ray(&l, num + 6, r) < 0) printf("none");
    else say(r, 3);
}

/* lens, from, to */
static void on_scale(void) {
    wg_lens l = lens(num), s;
    if (wg_lens_scale(&l, num[6], num[7], num[8], num[9], &s) < 0) printf("none");
    else say(&s.fx, 6);
}

/* 4 points */
static void on_line(void) {
    double p[2] = { 0, 0 }, spread[2] = { -1, -1 }, e = wg_fit(p, 2, 4, line_errors, num, spread);
    if (e < 0) printf("none");
    else { say(p, 2); printf(" "); say(&e, 1); printf(" "); say(spread, 2); }
}

/* lens, pose, half the square, noise: the two answers and their errors */
static void on_pose(void) {
    wg_lens l = lens(num);
    wg_pose p = wg_pose_of(num + 6), found[2];
    double at[4][2], px[4][2], e[2];
    wg_mark_corners(0, 0, 2 * num[12], at);
    for (int k = 0; k < 4; k++) {
        double point[3];
        wg_pose_point(&p, (double[3]){ at[k][0], at[k][1], 0 }, point);
        wg_lens_pixel(&l, point, px[k]);
        for (int a = 0; a < 2; a++) px[k][a] += num[13] * gauss(&seed);
    }
    if (wg_pose_find(&l, at, px, 4, found, e) < 0) printf("none");
    else { say(found[0].turn, 6); printf(" "); say(found[1].turn, 6); printf(" "); say(e, 2); }
}

/* lens, half the square, the pixels its corners are seen at: as "pose" */
static void on_corners(void) {
    wg_lens l = lens(num);
    wg_pose found[2];
    double at[4][2], e[2];
    wg_mark_corners(0, 0, 2 * num[6], at);
    if (wg_pose_find(&l, at, (const double (*)[2])(num + 7), 4, found, e) < 0) printf("none");
    else { say(found[0].turn, 6); printf(" "); say(found[1].turn, 6); printf(" "); say(e, 2); }
}

/* a gate's four places: its marker */
static void on_number(void) {
    static wg_course one = { .n = 1 };
    for (int i = 0; i < WG_PICKS; i++) one.gate[0].pick[i] = (int)num[i];
    printf("%d", wg_course_marker(&one, 0));
}

/* a gate's four places */
static void on_shape(void) {
    wg_shape s;
    wg_shape_make(&(wg_gate){ { (int)num[0], (int)num[1], (int)num[2], (int)num[3] } }, &s);
    printf("%d", s.closed);
    for (int i = 0; i < s.n; i++) printf(" %.3f %.3f", s.at[i][0], s.at[i][1]);
}

/* pose: the camera's place on the sheet's axes */
static void on_camera(void) {
    wg_pose p = wg_pose_of(num);
    double at[3];
    wg_pose_camera(&p, at);
    say(at, 3);
}

/* shape, size, colour, side: the opening's middle, and how far its edge is from there */
static void on_opening(void) {
    double v[3];
    wg_shape_opening(&(wg_gate){ { (int)num[0], (int)num[1], (int)num[2], (int)num[3] } }, v, v + 2);
    say(v, 3);
}

static wg_trail trail;
static void on_trail_begin(void) { trail.n = 0; }

/* ms, x, y, z */
static void on_sight(void) { wg_trail_add(&trail, &(wg_sight){ (int64_t)num[0], { num[1], num[2], num[3] } }); }

/* how many before the last */
static void on_back(void) {
    const wg_sight *s = wg_trail_back(&trail, (int)num[0]);
    if (s) printf("%lld %.0f %.0f %.0f", (long long)s->ms, s->at[0], s->at[1], s->at[2]);
    else printf("none");
}

static void on_path(void) {
    double at[2];
    if (wg_path_end(&trail, at) < 0) printf("none");
    else say(at, 2);
}

/* when the drone was at the clock's line */
static void on_line_when(void) { printf("%.3f", wg_line_when(&trail)); }

static wg_route route;
static void say_route(void) { for (int i = 0; i < route.n; i++) printf(" %d", route.number[i]); }

/* the markers flown through one after the other: whether all are known at the last one, and the track */
static void on_learn(void) {
    int known = 0;
    route.n = 0;
    for (int i = 0; num[i]; i++) known = wg_route_learn(&route, (int)num[i]);
    printf("%s", known ? "known" : "not yet");
    say_route();
}

static void take_route(void) { for (route.n = 0; num[route.n]; route.n++) route.number[route.n] = (int)num[route.n]; }

/* the track's markers, or none: the one there is; the folder */
static void on_route_save(void) {
    if (num[0]) take_route();
    printf("%d", wg_route_save(words[1], &route));
}
static void on_route_load(void) {
    printf("%d", wg_route_load(words[1], &route));
    say_route();
}

static void say_time(const char *what, double ms) { if (ms > 0) printf(" %s %.0f", what, ms); }

static wg_laps laps;
/* the track's markers: a race over it begins */
static void on_laps(void) {
    memset(&laps, 0, sizeof laps);
    take_route();
}
/* marker, verdict, ms: what comes of it, the lap's number, the next gate's, and the times */
static void on_flown(void) {
    static const char *const said[] = { "nothing", "started", "gate", "done", "missed", "again" };
    printf("%s", said[wg_laps_pass(&laps, &route, &(wg_pass){ .number = (int)num[0], .verdict = (int)num[1], .ms = num[2] })]);
    if (laps.running) printf(" lap %d next %d", laps.times.laps + 1, laps.next + 1);
    say_time("last", laps.times.last);
    say_time("best", laps.times.best);
    say_time("best3", laps.times.best3);
}
static void on_landed(void) { wg_laps_stop(&laps); }
static void on_route(void) { say_route(); }

static wg_flight race_flight;
static void race_meets(int gate) {
    int k = 0;
    while (k < race_flight.n && race_flight.met[k] != gate) k++;
    if (k == race_flight.n) race_flight.met[race_flight.n++] = gate;
}
static wg_passes passes;
static wg_pass told_last;
static void on_race_time(void) { printf("%.0f", told_last.ms); }
static void on_race_begin(void) {
    memset(&race_flight, 0, sizeof race_flight);
    wg_pass_begin(&passes);
}

/* ms; then of each marker in the picture: number, the drone's x, y, z from it. The passes known by then */
static void on_race(void) {
    const int64_t ms = (int64_t)num[0];
    for (const double *m = num + 1; m[0] > 0; m += 4) {
        const int gate = (int)m[0] - 1;
        race_meets(gate);
        race_flight.track[gate] = (wg_track){ .known = 1, .ms = ms, .pose = { .at = { -m[1], -m[2], -m[3] } } };
    }
    wg_pass_see(&passes, &race_flight, ms);
    wg_pass p;
    for (int n = 0; wg_pass_next(&passes, &race_flight, ms, &p); told_last = p, n++) printf("%s%s %d", n ? ", " : "", wg_pass_said[p.verdict], p.number);
}

static void on_forget(void) {
    memset(&track, 0, sizeof track);
}

/* ms, two poses, two errors */
static void on_see(void) {
    wg_track_see(&track, (wg_pose[2]){ wg_pose_of(num + 1), wg_pose_of(num + 7) }, num + 13, (int64_t)num[0], !num[15]);
}

/* the turn: the track is seen turned */
static void on_track_turn(void) { wg_track_turn(&track, num); }

/* ms */
static void on_at(void) {
    wg_pose p;
    if (wg_track_at(&track, (int64_t)num[0], &p) < 0) printf("lost");
    else say(p.turn, 6);
}

/* w, h, closed, rgb; beads; pixels to tell. Lit pixels: all, those without a tile or that cannot be seen,
 * those left after a wipe; then the pixels */
static void on_neon(void) {
    int w = (int)num[0], h = (int)num[1], closed = (int)num[2], n = 0, lit = 0, untold = 0, left = 0;
    uint32_t rgb = (uint32_t)num[3], *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    wg_canvas c = { px, tiles, w, h };
    wg_bead bead[20];
    for (int all = numbers(words[1]); 3 * n + 2 < all; n++) bead[n] = (wg_bead){ num[3 * n], num[3 * n + 1], num[3 * n + 2] };
    wg_neon_tube(&c, (wg_box){ 0, 0, w, h }, bead, n, closed, rgb);
    for (int i = 0; i < w * h; i++) if (px[i]) { lit++; untold += !tiles[i / w / WG_TILE * WG_TILES(w) + i % w / WG_TILE] || !(px[i] >> 24); }
    uint32_t told[20];
    int tell = numbers(words[2]) / 2;
    for (int i = 0; i < tell; i++) told[i] = px[(int)num[2 * i + 1] * w + (int)num[2 * i]];
    wg_canvas_wipe(&c);
    for (int i = 0; i < w * h; i++) left += px[i] != 0;
    for (int i = 0; i < WG_TILES(w) * WG_TILES(h); i++) left += tiles[i];
    printf("%d %d %d", lit, untold, left);
    for (int i = 0; i < tell; i++) printf(" %08x", told[i]);
    free(px);
    free(tiles);
}

/* a step's times, ms: what it usually takes after them */
static void on_usual(void) {
    cost = (wg_cost){ .debug = 1 };
    for (int i = 0; num[i] > 0; i++) wg_cost_add(&cost, WG_DRAW, num[i]);
    printf("%.3f", cost.usual[WG_DRAW]);
}

/* ms: this thread's own time for sleeping and for working so long */
static void on_busy(void) {
    double from = wg_clock_busy();
    tgc_sleep_ms((int)num[0]);
    double slept = wg_clock_busy() - from;
    while (wg_clock_busy() - from - slept < num[0]) if (wg_clock_now() > from + 1e12) break;
    printf("%.2f %.2f", slept, wg_clock_busy() - from - slept);
}

static void on_usual_told(void) {
    wg_cost_tell(&cost, 0);
    printf("%.3f", cost.usual[WG_DRAW]);
}

/* file */
static void on_switch_on(void) {
    printf("%d", wg_switch_on(words[0]));
}

/* file: the program that runs, and whether one was killed */
static void on_switch(void) {
    printf("%d %d", (int)wg_switch_running(words[0]), wg_switch_killed(words[0]));
}

/* n, then of n places whether for the marker before, and whether it was there: markers looked for and read */
static void on_markers(void) {
    wg_cost c = { 0 };
    for (int i = 0; i < (int)num[0]; i++) wg_cost_marker(&c, (int)num[1 + 2 * i], (int)num[2 + 2 * i]);
    printf("%d %d", c.wanted, c.read);
}

/* of each time following: ms, of those work, places, pixels: told in the log, then told again after one of 1 ms */
static void on_follows(void) {
    wg_cost c = { .debug = 1, .since = tgc_mono_ms() - 1000 };
    for (int i = 0; num[i] > 0; i += 4) wg_cost_follow(&c, num[i], num[i + 1], (int)num[i + 2], (int)num[i + 3]);
    wg_cost_tell(&c, 0);
    wg_cost_follow(&c, 1, 1, 1, 100);
    wg_cost_tell(&c, 0);
    printf("told");
}

/* of five searches at full size the markers and whether the picture was overwritten, and of three at half: told in the log */
static void on_searches(void) {
    wg_cost c = { .debug = 1, .since = tgc_mono_ms() - 1000 };
    for (int i = 0; i < 5; i++) wg_cost_search(&c, WG_FULL, 90, 120, 30, (int)num[2 * i], (int)num[2 * i + 1]);
    for (int i = 0; i < 3; i++) wg_cost_search(&c, WG_HALF, 40, 50, 10, i == 1, 0);
    wg_cost_tell(&c, 0);
    printf("told");
}

/* phases of how often a picture comes, whether in another buffer, and for how long, ms: pictures taken and looks in each */
static void on_pace(void) {
    wg_pace p = { 0 };
    uint64_t buffer = 0;
    int64_t now = 1000;
    for (int i = 0; num[i]; i += 3) {
        int taken = 0, looks = 0;
        for (int64_t end = now + (int64_t)num[i + 2]; now < end;) {
            if (wg_pace_look(&p, now)) {
                looks++;
                buffer = 7 + (num[i + 1] ? (uint64_t)(now / (int)num[i]) : 0);
            }
            int wait = wg_pace_wait(&p, buffer, now);
            taken += !wait;
            now += wait ? wait : 1;             /* taking one takes a while too */
        }
        printf("%s%d %d", i ? " " : "", taken, looks);
    }
}

/* a buffer and ms, again and again: whether to look, and how long to wait */
static void on_pace_steps(void) {
    wg_pace p = { 0 };
    for (int i = 0; num[i]; i += 2) {
        const int look = wg_pace_look(&p, (int64_t)num[i + 1]);
        printf("%s%d %d", i ? " " : "", look, wg_pace_wait(&p, (uint64_t)num[i], (int64_t)num[i + 1]));
    }
}

/* pictures with a gate: how long each took, of it work, waited for a core (less than 0: not known), ms */
static void on_with_gate(void) {
    wg_cost c = { .debug = 1, .since = tgc_mono_ms() - 1000 };
    for (int i = 0; num[i] > 0; i += 3) wg_cost_with_gate(&c, &(wg_round){ num[i], num[i + 1], num[i + 2] });
    wg_cost_tell(&c, 1);
    wg_cost_tell(&c, 1);
}

/* ms this thread had waited for a core at the last line (less than 0: not known), and how many seconds ago that was: told in the log, and told again a second later */
static void on_queued(void) {
    wg_cost c = { .debug = 1, .since = tgc_mono_ms() - (int64_t)(num[1] * 1000), .waited = num[0] };
    wg_cost_tell(&c, 0);
    c.since -= 1000;
    wg_cost_tell(&c, 0);
}

/* gates; ms; debug: a picture that takes so long, asleep: pictures with a gate; all its time, of it work; the same of those with a gate; of how many the waiting is known, and how long it was */
static void on_round(void) {
    wg_cost c = { .debug = (int)num[2] };
    while (wg_clock_busy() < 20);       /* work before the picture is not the picture's */
    const wg_round began = wg_cost_begin(&c);
    tgc_sleep_ms((int)num[1]);
    wg_cost_end(&c, &began, (int)num[0]);
    printf("%d %.2f %.2f %.2f %.2f %d %.2f", c.gate.pictures, c.ms[WG_WHOLE], c.ms[WG_WORK], c.gate.ms, c.gate.busy, c.gate.known, c.gate.waited);
}

/* debug, gates, ms: two pictures, each with so much work on its tubes: told in the log */
static void on_parts(void) {
    wg_cost c = { .debug = (int)num[0] };
    char *much = mmap(NULL, 1 << 23, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    madvise(much, 1 << 23, MADV_NOHUGEPAGE);
    memset(much, 1, 1 << 23);           /* 2048 pages, before the first line */
    wg_cost_tell(&c, 0);
    char *more = mmap(NULL, 1 << 18, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    madvise(more, 1 << 18, MADV_NOHUGEPAGE);
    memset(more, 1, 1 << 18);           /* 64 pages, after it */
    for (int i = 0; i < 2; i++, c.pictures++) {
        const wg_round began = wg_cost_begin(&c);
        const double at = wg_cost_part(&c, WG_WIPE, wg_cost_turn(&c, i, wg_cost_mark(&c))), from = wg_clock_busy();
        while (wg_clock_busy() - from < num[2]);
        wg_cost_part(&c, WG_PUSH, wg_cost_part(&c, WG_TUBES, at));
        wg_cost_end(&c, &began, (int)num[1]);
    }
    wg_cost_tell(&c, 1);
    munmap(much, 1 << 23);
    munmap(more, 1 << 18);
}

/* the work on each part of a picture with a gate: what is counted for the pictures with one */
static void on_gate_parts(void) {
    wg_cost c = { 0 };
    const int parts = (int)(sizeof c.part / sizeof *c.part);
    for (int i = 0; i < parts; i++) c.part[i] = num[i];
    wg_cost_with_gate(&c, &(wg_round){ 0 });
    for (int i = 0; i < parts; i++) printf("%s%.0f", i ? " " : "", c.gate.part[i]);
}

/* ms; two folders: what the real-time threads did until the second one took the first one's place, so much later. How long it took in all, ms */
static void on_others(void) {
    char was[TGC_PATH_MAX];
    const int64_t began = tgc_mono_ms();
    wg_others *o = wg_others_begin();
    tgc_sleep_ms((int)num[0]);
    snprintf(was, sizeof was, "%s.was", words[1]);
    if (rename(words[1], was) || rename(words[2], words[1])) printf("none");
    wg_others_tell(o);
    printf("%lld", (long long)(tgc_mono_ms() - began + 1));
}

static int files_open(void) {
    int n = 0;
    DIR *d = opendir("/proc/self/fd");
    while (readdir(d)) n++;
    closedir(d);
    return n;
}

/* how many files and bytes more are in use after the real-time threads were told of ten times, than after the first */
static void on_others_left(void) {
    int files = 0;
    size_t bytes = 0;
    for (int i = 0; i < 11; i++) {
        wg_others_tell(wg_others_begin());
        if (i == 0) files = files_open(), bytes = mallinfo2().uordblks + mallinfo2().hblkhd;
    }
    printf("%d %ld", files_open() - files, (long)(mallinfo2().uordblks + mallinfo2().hblkhd - bytes));
}

/* what was counted in 10 s, all of it known: its lines in the log */
static void on_known(void) {
    wg_cost c = {
        .debug = 1, .since = tgc_mono_ms() - 10000, .pictures = 500, .unturned = 7, .wanted = 480, .read = 450, .torn = 6, .torn_found = 4,
        .times = { 500, 500, 500, 500, 500, 500 }, .ms = { 1000, 1500, 2000, 2500, 3000, 1750 }, .longest = { 21, 11, 2, 345678 },
        .search = { { 70, 40, 1400, 2800, 350 }, { 150, 90, 1050, 2250, 450 } },
        .gate = { 400, 25, 200, 5200, 4400, 300, { 1040, 80, 800, 200, 40, 1600, 360, 20 } }, .idle = 100, .all = 1000, .waited = 100,
    };
    wg_cost_tell(&c, 3);
}
/* since, now, ms; debug: whether the log is due a line */
static void on_due(void) { printf("%d", wg_cost_due(&(wg_cost){ .since = (int64_t)num[0], .debug = (int)num[2] }, (int64_t)num[1])); }

/* a busy flight's ten seconds, all numbers as long as they get */
static void on_most(void) {
    wg_cost c = { .debug = 1, .since = tgc_mono_ms() - 10000, .pictures = 600, .wanted = 6000, .read = 6000, .search = { { 600, 600, 60000, 60000, 60000 }, { 600, 600, 60000, 60000, 60000 } }, .torn = 600, .torn_found = 600, .longest = { 1000, 1000, 32, 40000000 }, .gate = { 600, 600, 600, 60000, 60000, 60000, { 60000, 60000, 60000, 60000, 60000, 60000, 60000 } }, .idle = 0, .all = 1 };
    for (int i = 0; i < WG_STEPS; i++) { c.ms[i] = 60000; c.times[i] = 600; }
    wg_cost_tell(&c, 10);
}

/* how long this thread has waited for a core, ms */
static void on_waited(void) { printf("%.2f", wg_clock_waited()); }

/* how long to wait, ms; an earlier run was killed */
static void on_ar(void) {
    static const volatile sig_atomic_t never;
    printf("%d", wg_ar_stop((int)num[0], (int)num[1], &never));
}

static void on_ar_start(void) {
    wg_ar_start();
}

/* w, h */
static void on_pane_open(void) {
    int w = (int)num[0], h = (int)num[1];
    canvas = (wg_canvas){ calloc((size_t)w * (size_t)h, 4), calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1), w, h };
    pane = wg_pane_open(w, h, 1);
    printf(pane ? "open" : "none");
}

/* x, y, w, h, 0xAARRGGBB: a canvas with nothing but this on it */
static void on_pane_show(void) {
    wg_canvas_wipe(&canvas);
    for (int y = (int)num[1]; y < (int)(num[1] + num[3]); y++) for (int x = (int)num[0]; x < (int)(num[0] + num[2]); x++) {
        canvas.px[y * canvas.w + x] = (uint32_t)num[4];
        canvas.tiles[y / WG_TILE * WG_TILES(canvas.w) + x / WG_TILE] = 1;
    }
    printf("%d", wg_pane_show(pane, &canvas, &cost));
}

static void on_pane_close(void) {
    wg_pane_close(pane);
    printf("closed");
}

/* two files */
static void on_video(void) {
    wg_video v;
    if (wg_video_parse(whole(words[0]), whole(words[1]), &v) < 0) printf("none");
    else printf("%d %d %d %d %d %llx %d %d", v.panel_w, v.panel_h, v.w, v.h, v.stride, (unsigned long long)v.address, v.dx, v.dy);
}

/* a file with the text of /proc/iomem; an address and how many bytes, in words, hexadecimal: how many parts, whether it holds them */
static void on_memory(void) {
    wg_memory m;
    wg_memory_parse(whole(words[1]), &m);
    printf("%d %d", m.n, wg_memory_holds(&m, strtoull(words[2], NULL, 16), strtoull(words[3], NULL, 16)));
}
/* what the panel under TG_ROOT shows in x, y, w, h (none: all of it): the sum of each row's bytes */
static void on_panel(void) {
    wg_panel *p = wg_panel_open();
    wg_video v;
    if (!p) printf("closed");
    else if (wg_panel_look(p, &v) < 0) printf("none");
    else {
        int part = num[2] > 0, x0 = part ? (int)num[0] : 0, y0 = part ? (int)num[1] : 0, w = part ? (int)num[2] : v.w, h = part ? (int)num[3] : v.h;
        uint8_t *px = malloc((size_t)w * (size_t)h);
        if (wg_panel_copy(p, &v, x0, y0, w, h, px, w) < 0) printf("unread");
        else for (int y = 0; y < h; y++) {
            long sum = 0;
            for (int x = 0; x < w; x++) sum += px[y * w + x];
            printf("%s%ld", y ? " " : "", sum);
        }
        free(px);
    }
    if (p) wg_panel_close(p);
}

/* What the panel under TG_ROOT shows, as few numbers: how many rows, the first two of the first one and the last of the last. */
static void on_panel_small(void) {
    wg_panel *p = wg_panel_open();
    wg_video v;
    static uint8_t small[WG_SMALL_W * WG_SMALL_H];
    int rows;
    if (wg_panel_look(p, &v) < 0 || wg_panel_small(p, &v, small) < 0) printf("unread");
    else {
        wg_small_step(v.w, v.h, &rows);
        printf("%d %d %d %d", rows, small[0], small[1], small[rows * WG_SMALL_W - 1]);
    }
    wg_panel_close(p);
}

/* what the panel under TG_ROOT shows, at half its size */
static void on_panel_half(void) {
    wg_panel *p = wg_panel_open();
    wg_video v;
    uint8_t half[64];
    if (wg_panel_look(p, &v) < 0 || wg_panel_half(p, &v, half) < 0) printf("unread");
    else for (int i = 0; i < (v.w / 2) * (v.h / 2); i++) printf("%s%d", i ? " " : "", half[i]);
    wg_panel_close(p);
}

/* one search at full size and one at half of a picture so wide: its size, how many markers and the first one's number, and whether the times are right; "none": not both in 5 s */
static void searched(wg_search *s, int w) {
    wg_sighting now, got[2] = { 0 };
    for (const int64_t until = tgc_mono_ms() + 5000; !(got[0].w && got[1].w) && tgc_mono_ms() < until;) {
        if (!wg_search_take(s, &now)) tgc_sleep_ms(1);
        else if (now.w == w) got[now.half] = now;
    }
    if (!got[0].w || !got[1].w) printf("none");
    else for (int i = 0; i < 2; i++) printf("%s%d %d %d %d %s", i ? ", " : "", got[i].w, got[i].h, got[i].n, got[i].n ? got[i].mark[0].number : 0, got[i].took_ms > 0 && got[i].copy_ms > 0 && got[i].copy_ms < got[i].all_ms ? got[i].torn ? "torn" : "timed" : "untimed");
}

/* how wide the pictures are that the panel under TG_ROOT shows in turn; a file: the regcfg of the second */
static void on_searched(void) {
    char path[TGC_PATH_MAX];
    wg_search *s = wg_search_begin();
    for (int i = 0; s && num[i]; i++) {
        if (i) { rename(words[1], tgc_path(path, sizeof path, TG_DISPLAY_REGCFG)); printf("; "); }
        searched(s, (int)num[i]);
    }
}

/* The panel's memory is written anew all the time, by turns dark and bright, a row after the other. */
static volatile int repainting;
static void *on_repaint(void *memory) {
    for (int bright = 0; repainting; bright = !bright) for (int y = 0; y < 1080; y++) memset((uint8_t *)memory + y * 1536, bright ? 200 : 40, 1440);
    return NULL;
}

/* where the picture is in the panel's memory, and that: whether a search at full size tells of a torn picture while it is painted, within 10 s, and after that; or what opening it said */
static void on_torn_look(void) {
    const int fd = open(words[1], O_RDWR);
    wg_look l;
    const int opened = wg_look_open(&l);
    if (opened) { printf("%d", opened); close(fd); return; }
    void *memory = mmap(NULL, 1536 * 1080, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (off_t)num[0]);
    wg_sighting now = { 0 };
    pthread_t thread;
    int torn = 0, still = 0;
    if (memory == MAP_FAILED) { printf("none"); return; }
    repainting = 1;
    pthread_create(&thread, NULL, on_repaint, memory);
    for (const int64_t until = tgc_mono_ms() + 10000; !torn && tgc_mono_ms() < until;) torn = wg_look_take(&l, &now) == 0 && !now.half && now.torn;
    repainting = 0;
    pthread_join(thread, NULL);
    for (int i = 0; i < 6; i++) still |= wg_look_take(&l, &now) == 0 && now.torn;
    printf("%d %d", torn, still);
    wg_look_close(&l);
    munmap(memory, 1536 * 1080);
    close(fd);
}

/* so many ms: the share of the time that the search took of a processor core, in percent, and whether it found the picture */
static void on_search_share(void) {
    struct timespec from, to;
    wg_search *s = wg_search_begin();
    wg_sighting now;
    int seen = 0;
    if (!s) { printf("none"); return; }
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &from);
    const int64_t began = tgc_mono_ms();
    while (tgc_mono_ms() - began < (int64_t)num[0]) { tgc_sleep_ms(20); seen += wg_search_take(s, &now); }
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &to);
    printf("%.0f %d", ((double)(to.tv_sec - from.tv_sec) * 1e3 + (double)(to.tv_nsec - from.tv_nsec) / 1e6) * 100 / (double)(tgc_mono_ms() - began), seen > 0);
}

/* times, ms; a file, or none: the regcfg from the last time on. The flight's markers are followed on the panel under TG_ROOT at each. Then markers looked for and read, the places and pixels of the longest, and whether that took any time */
static void on_followed(void) {
    wg_panel *p = wg_panel_open();
    wg_finder *finder = wg_finder_open(1);
    wg_cost c = { .debug = 1 };
    static wg_swing swing;
    wg_video v;
    char path[TGC_PATH_MAX];
    uint8_t *room = malloc(1920 * 1080);
    if (!p || !finder || !room || wg_panel_look(p, &v) < 0) printf("none");
    else {
        wg_swing_begin(&swing, &flight.lens, v.w, v.h);
        for (int i = 0; num[i]; i++) {
            if (!num[i + 1] && words[1][0]) { rename(words[1], tgc_path(path, sizeof path, TG_DISPLAY_REGCFG)); wg_panel_look(p, &v); }
            wg_follow(&flight, &swing, p, &v, finder, room, (int64_t)num[i], &c);
        }
        printf("%d %d %d %d %s", c.wanted, c.read, c.longest.places, c.longest.pixels, c.longest.ms > 0 && c.longest.ms < 10000 && c.longest.busy > 0 && c.longest.busy < 10000 ? "timed" : "untimed");
    }
    if (finder) wg_finder_close(finder);
    if (p) wg_panel_close(p);
    free(room);
}

/* two times, ms; a file: whether there is a picture, then with the file gone after the one time, and after the other */
static void on_panel_later(void) {
    wg_panel *p = wg_panel_open();
    wg_video v;
    for (int i = 0; p && i < 3; i++) {
        if (i) tgc_sleep_ms((int)num[i - 1]);
        printf("%s%s", i ? " " : "", wg_panel_look(p, &v) == 0 ? "seen" : "none");
        if (!i) remove(words[1]);
    }
    if (p) wg_panel_close(p);
}

/* rows of before, copy, after: whether the copy is torn. Each stands for as many as are not looked at */
static void on_torn(void) {
    enum { W = 4, MOST = 8 };
    static uint8_t was[W * MOST], copy[W * MOST * WG_TORN_EVERY], is[W * MOST];
    int rows = 0;
    for (; num[3 * rows]; rows++) {
        memset(was + W * rows, (int)num[3 * rows], W);
        memset(copy + W * WG_TORN_EVERY * rows, (int)num[3 * rows + 1], W * WG_TORN_EVERY);
        memset(is + W * rows, (int)num[3 * rows + 2], W);
    }
    printf("%d", wg_torn(was, copy, is, W, rows * WG_TORN_EVERY));
}

/* the first byte of each row looked at */
static void on_torn_rows(void) {
    wg_panel *p = wg_panel_open();
    wg_video v;
    uint8_t rows[4096] = { 0 };
    if (!p || wg_panel_look(p, &v) < 0) printf("none");
    else if (wg_torn_rows(p, &v, rows) < 0) printf("unread");
    else for (int i = 0; i < WG_TORN_ROWS(v.h); i++) printf("%s%d", i ? " " : "", rows[i * v.w]);
    if (p) wg_panel_close(p);
}

/* marker, fov, noise, aside, turned, mm: what is found in a simulated picture and its pose */
static void on_look(void) {
    view_camera cam = { 1440, 1080, num[1], 0.7, 0.7, num[2] };
    picture im = view_sheet(&cam, (int)num[0], TG_GATE_MARKER_MM, num[5], num[3], num[4], 1);
    double focal = 1080 / (num[1] * M_PI / 180 / 2 / hypot(0.5 * 4 / 3, 0.5));
    wg_lens l = { focal, focal, 720, 540, 0, 0 };
    wg_finder *finder = wg_finder_open(2);
    wg_mark m[4];
    int n = finder ? wg_find(finder, im.px, im.w, im.h, im.w, m, 4) : 0;
    printf("%d", n);
    if (n) {
        wg_pose p[2];
        double e[2], at[4][2];
        wg_mark_corners(0, 0, TG_GATE_MARKER_MM, at);
        printf(" %d ", m[0].number);
        if (wg_pose_find(&l, at, m[0].corner, 4, p, e) == 0) { say(p[0].turn, 6); printf(" "); say(e, 2); }
    }
    if (finder) wg_finder_close(finder);
    free(im.px);
}

/* lens */
static void on_widest(void) {
    wg_lens l = lens(num);
    printf("%.6f", wg_lens_widest(&l));
}

/* lens, w, h: begins one */
static void on_flight(void) {
    wg_lens l = lens(num);
    wg_flight_begin(&flight, &l, (int)num[6], (int)num[7]);
}

/* ms, pose, number, hint: a gate's marker is seen, or was some time ago */
static void on_marker(void) {
    wg_mark m = { .number = (int)num[7] };
    wg_pose p = wg_pose_of(num + 1);
    double at[4][2];
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, at);
    for (int k = 0; k < 4; k++) {
        double point[3];
        wg_pose_point(&p, (double[3]){ at[k][0], at[k][1], 0 }, point);
        wg_lens_pixel(&flight.lens, point, m.corner[k]);
    }
    if (num[8]) wg_flight_hint(&flight, &m, 1, (int64_t)num[0]);
    else wg_flight_see(&flight, &m, 1, (int64_t)num[0]);
}

/* ms, whether it is known, the turn: the camera turned so since the last time */
static void on_turn(void) { wg_flight_turn(&flight, num[1] ? num + 2 : NULL, (int64_t)num[0]); }

/* A marker's cells round x, y as far from their mean as they are, together 1. */
static void plain_cells(const wg_part *p, double x, double y, double side, double out[WG_HOLD_CELLS * WG_HOLD_CELLS]) {
    enum { N = WG_HOLD_CELLS };
    const double cell = side * 1.5 / N;
    double mean = 0, all = 0;
    for (int i = 0; i < N * N; i++) mean += out[i] = p->px[(int)(y - p->y0 + (i / N - (N - 1) / 2.0) * cell) * p->w + (int)(x - p->x0 + (i % N - (N - 1) / 2.0) * cell)];
    for (int i = 0; i < N * N; i++) { out[i] -= mean / (N * N); all += out[i] * out[i]; }
    for (int i = 0; i < N * N; i++) out[i] /= sqrt(all);
}

/* looked.c */
extern long looked;
int looked_find(wg_held *h, const wg_part *p, double x, double y);

/* w, a part of the picture, the marker's middle and side; the marker clear, then blurred, to be looked for from there on. How far it is held from the best of
 * all places two sides around, an eighth of a side apart, each looked at by itself, in sides; and how much it looked up, as so many times what looking at them is */
static void on_hold_cost(void) {
    const int w = (int)num[0];
    const wg_box b = { (int)num[1], (int)num[2], (int)num[3], (int)num[4] };
    const int wide = b.x1 - b.x0, high = b.y1 - b.y0;
    const double x = num[5], y = num[6], side = num[7];
    uint8_t *px = malloc((size_t)wide * (size_t)high);
    const wg_part part = { px, b.x0, b.y0, wide, high };
    wg_held kept = { 0 }, held = { 0 };
    double was[WG_HOLD_CELLS * WG_HOLD_CELLS], is[WG_HOLD_CELLS * WG_HOLD_CELLS], corner[4][2], best = 0, at[2] = { 0, 0 };
    wg_mark_corners(x, y, side, corner);
    for (int i = 0; i < 2; i++) {
        FILE *in = fopen(words[1 + i], "r");
        for (int r = 0; r < high; r++) if (fseek(in, (long)(b.y0 + r) * w + b.x0, SEEK_SET) || fread(px + r * wide, 1, (size_t)wide, in) != (size_t)wide) printf("unread ");
        fclose(in);
        if (i) continue;
        wg_hold_keep(&kept, &part, corner);
        plain_cells(&part, x, y, side, was);
    }
    for (int k = 0; k < 33 * 33; k++) {
        const double to[2] = { x + (k % 33 - 16) * side / 8, y + (k / 33 - 16) * side / 8 };
        double alike = 0;
        plain_cells(&part, to[0], to[1], side, is);
        for (int c = 0; c < WG_HOLD_CELLS * WG_HOLD_CELLS; c++) alike += is[c] * was[c];
        if (alike > best) { best = alike; at[0] = to[0]; at[1] = to[1]; }
    }
    held = kept;
    looked = 0;
    if (looked_find(&held, &part, x, y) < 0) printf("none ");
    printf("%.3f %.3f", hypot((held.corner[0][0] + held.corner[2][0]) / 2 - at[0], (held.corner[0][1] + held.corner[2][1]) / 2 - at[1]) / side, (double)looked / (33 * 33 * 2 * WG_HOLD_CELLS));
    free(px);
}

/* ms */
static void on_windows(void) {
    wg_window b[8];
    int n = wg_windows(&flight, (int64_t)num[0], b, 8);
    printf("%d", n);
    for (int i = 0; i < n; i++) printf(" %d %d %d %d %d", b[i].box.x0, b[i].box.y0, b[i].box.x1, b[i].box.y1, b[i].number);
}

/* ms; a picture's file, of the size of "flight": each window looked at as fly does. Whether a marker was read, and where the middle of the first window's is then */
static void on_part(void) {
    const int64_t ms = (int64_t)num[0];
    const int w = flight.w, h = flight.h;
    uint8_t *px = malloc((size_t)w * (size_t)h), *room = malloc((size_t)w * (size_t)h);
    FILE *in = fopen(words[1], "r");
    wg_finder *finder = wg_finder_open(1);
    wg_window look[WG_MARKS];
    int first = 0, number = 0;
    if (px && room && in && finder && fread(px, (size_t)w, (size_t)h, in) == (size_t)h) {
        wg_cost c = { 0 };
        const int n = wg_windows(&flight, ms, look, WG_MARKS);
        for (int i = 0; i < n; i++) {
            const wg_box b = look[i].box;
            const int wide = b.x1 - b.x0, high = b.y1 - b.y0;
            uint8_t *its = room + w * h - wide * high;         /* at its end: reading on past the part is an error */
            const wg_part part = { its, b.x0, b.y0, wide, high };
            for (int y = 0; y < part.h; y++) memcpy(its + y * part.w, px + (b.y0 + y) * w + b.x0, (size_t)part.w);
            first |= wg_follow_part(&flight, &look[i], &part, finder, ms, &c);
            number = look[0].number;
        }
    }
    wg_pose p;
    double at[2];
    if (number && wg_track_at(&flight.track[number - 1], ms, &p) == 0) {
        wg_lens_pixel(&flight.lens, p.at, at);
        printf("%d ", first);
        say(at, 2);
    } else printf("none");
    if (finder) wg_finder_close(finder);
    if (in) fclose(in);
    free(px);
    free(room);
}

/* ms, dx, dy, canvas w, h: gates, then the solid pixels' box and one of their colours */
static void on_draw(void) {
    int w = (int)num[3], h = (int)num[4], x0 = w, y0 = h, x1 = 0, y1 = 0;
    uint32_t *px = calloc((size_t)w * (size_t)h, 4), edge = 0;
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    int n = wg_tubes_draw(&flight, (int64_t)num[0], &(wg_canvas){ px, tiles, w, h }, (int)num[1], (int)num[2]);
    for (int i = 0; i < w * h; i++) if (px[i] >> 24 > 240) {
        int x = i % w, y = i / w;
        x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
        y0 = y < y0 ? y : y0; y1 = y > y1 ? y : y1;
        edge = px[i];
    }
    printf("%d %d %d %d %d %u", n, x0, y0, x1, y1, edge & 0xffffff);
    free(px);
    free(tiles);
}

/* What is on a canvas: how many pixels, those without a tile, the box round them, the most alpha, how many are white and how many black */
static void say_canvas(const wg_canvas *c) {
    int n = 0, untold = 0, x0 = c->w, y0 = c->h, x1 = -1, y1 = -1, white = 0, black = 0;
    uint32_t most = 0;
    for (int i = 0; i < c->w * c->h; i++) {
        const uint32_t px = c->px[i];
        const int x = i % c->w, y = i / c->w;
        if (!(px >> 24)) continue;
        n++;
        untold += !c->tiles[y / WG_TILE * WG_TILES(c->w) + x / WG_TILE];
        x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
        y0 = y < y0 ? y : y0; y1 = y > y1 ? y : y1;
        most = px >> 24 > most ? px >> 24 : most;
        white += (px & 0xffffff) == 0xffffff;
        black += (px & 0xffffff) == 0;
    }
    printf("%d %d %d %d %d %d %u %d %d", n, untold, x0, y0, x1, y1, most, white, black);
}

/* w, h, x, bottom, high, alpha, the part to draw in; the character; a colour that was there before, if any: what is on the canvas, or its pixels as 1 and 0, row by row */
static void on_letter(void) {
    const int w = (int)num[0], h = (int)num[1];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    const wg_canvas c = { px, tiles, w, h };
    const uint32_t before = words[2] ? (uint32_t)strtoul(words[2], NULL, 16) : 0;
    for (int i = 0; i < w * h; i++) px[i] = before;
    wg_letter_draw(&c, (wg_box){ (int)num[7], (int)num[8], (int)num[9], (int)num[10] }, words[1][0], &(wg_letter){ num[2], num[3], num[5], (int)num[4], (int)num[6], WG_WHITE });
    if (before) printf("%08x %08x", px[0], px[(int)num[12] * w + (int)num[11]]);
    else if (num[11] > 0) for (int i = 0; i < w * h; i++) putchar(px[i] >> 24 > 127 && (px[i] & 255) > 127 ? '1' : '0');
    else say_canvas(&c);
    free(px);
    free(tiles);
}

/* How many pixels are not as before though no tile tells it, then all of them. */
static void say_pixels(const wg_canvas *c, uint32_t before) {
    int untold = 0;
    for (int i = 0; i < c->w * c->h; i++) untold += c->px[i] != before && !c->tiles[i / c->w / WG_TILE * WG_TILES(c->w) + i % c->w / WG_TILE];
    printf("%d ", untold);
    for (int i = 0; i < c->w * c->h; i++) printf("%08x", c->px[i]);
}
/* w, h, a box, how round, its colour and alpha; what every pixel is before: how many are not told of, and all of them */
static void on_box(void) {
    const int w = (int)num[0], h = (int)num[1];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    const uint32_t before = (uint32_t)strtoul(words[1], NULL, 16);
    for (int i = 0; i < w * h; i++) px[i] = before;
    wg_box_fill(&(wg_canvas){ px, tiles, w, h }, (wg_box){ (int)num[2], (int)num[3], (int)num[4], (int)num[5] }, (int)num[6], (uint32_t)num[7], num[8]);
    say_pixels(&(wg_canvas){ px, tiles, w, h }, before);
    free(px);
    free(tiles);
}

/* w, h, x, y, then the drawing's w and h, and of a box in it x0, y0, x1, y1, its colour and alpha, whether there is one white pixel and its x, y; what is on the canvas before: as box */
static void on_stamp(void) {
    const int w = (int)num[0], h = (int)num[1], wide = (int)num[4], high = (int)num[5];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4), *own = calloc((size_t)wide * (size_t)high, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1), *own_tiles = calloc((size_t)WG_TILES(wide) * (size_t)WG_TILES(high), 1);
    const uint32_t before = (uint32_t)strtoul(words[1], NULL, 16);
    for (int i = 0; i < w * h; i++) px[i] = before;
    if (num[12]) px[(int)num[14] * w + (int)num[13]] = 0xffffffff;
    const wg_canvas drawing = { own, own_tiles, wide, high };
    wg_box_fill(&drawing, (wg_box){ (int)num[6], (int)num[7], (int)num[8], (int)num[9] }, 0, (uint32_t)num[10], num[11]);
    wg_stamp(&(wg_canvas){ px, tiles, w, h }, &drawing, (int)num[2], (int)num[3]);
    say_pixels(&(wg_canvas){ px, tiles, w, h }, before);
    free(px);
    free(tiles);
    free(own);
    free(own_tiles);
}

/* height, style; the character */
static void on_letter_width(void) { printf("%d", wg_glyph_width(words[1][0], (int)num[0], (int)num[1])); }

/* w, h, x, bottom, high, rgb, style; the text: its width, and what is on the canvas */
static void on_text(void) {
    const int w = (int)num[0], h = (int)num[1];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    const wg_canvas c = { px, tiles, w, h };
    int coloured = 0;
    wg_text_draw(&c, (wg_box){ 0, 0, w, h }, words[1], (wg_letter){ num[2], num[3], 1, (int)num[4], (int)num[6], (uint32_t)num[5] });
    for (int i = 0; i < w * h; i++) coloured += (px[i] & 0xffffff) == (uint32_t)num[5];
    printf("%d %d ", wg_text_width(words[1], (int)num[4], (int)num[6]), coloured);
    say_canvas(&c);
    free(px);
    free(tiles);
}

static wg_race race;
/* the track's markers, or none: a race over it */
static void on_race_new(void) {
    memset(&race, 0, sizeof race);
    take_route();
    race.route = route;
}
static void on_race_learn(void) { wg_race_learn(&race); }
static void on_race_give_up(void) { wg_race_give_up(&race); }
static void on_race_land(void) { wg_laps_stop(&race.laps); }
static void on_race_of(void) { wg_race_of(&race, (int)num[0]); }
static void on_race_wait(void) { wg_race_wait(&race, (int64_t)num[0]); }

/* marker, verdict, the time at the line, the time it is known, ms: whether the track is learned, and the track */
static void on_race_pass(void) {
    printf("%d", wg_race_pass(&race, &(wg_pass){ .number = (int)num[0], .verdict = (int)num[1], .ms = num[2] }, (int64_t)num[3]));
    route = race.route;
    say_route();
}

/* the settings Game, Laps and Time: the kind of game, how many laps, and how long it takes, ms */
static void on_game(void) {
    const wg_game g = wg_game_of(words[1], words[2], words[3]);
    printf("%s %d %lld", (const char *const[]){ [WG_NO_GAME] = "none", [WG_RACE] = "race", [WG_TIME_ATTACK] = "time attack", [WG_CHASE] = "chase" }[g.kind], g.laps, (long long)g.ms);
}

/* whether it is open, and where */
static void on_menu(void) {
    wg_box at;
    const int open = wg_menu_look(&at);
    printf("%d %d %d %d %d", open, at.x0, at.y0, at.x1, at.y1);
    if (open != wg_menu_open()) printf(" or not");
}

/* how long it takes, ms; whether it begins, and ms, pairs: after each what is called out then, how much time is left, whether something done just then was in the game, and whether the time was up just now */
static void on_timed_film(void) {
    const int n = numbers(words[1]);
    wg_timed r = { .length = (int64_t)num[0] };
    for (int i = 1; i + 1 < n; i += 2) {
        const int64_t ms = (int64_t)num[i + 1];
        if (num[i]) wg_timed_begin(&r, ms);
        printf("%s%d %.0f %d %d", i > 1 ? ", " : "", wg_timed_calls(&r, ms), wg_timed_left(&r, ms), wg_timed_has(&r, (double)ms), wg_timed_over(&r, ms));
    }
}

/* gates, luck, how often the next one is taken: each time the gate that is to be flown and the one after it, and how many of the gates count then */
static void on_chase(void) {
    wg_chase c;
    memset(&c, 0x5a, sizeof c);
    wg_chase_begin(&c, (int)num[0], (unsigned)num[1]);
    for (int i = 0; i <= (int)num[2]; i++) {
        int wanted = 0;
        for (int k = 0; k < (int)num[0]; k++) wanted += wg_chase_wants(&c, k);
        printf("%s%d %d %d %d", i ? ", " : "", c.now, c.then, wanted, wg_chase_wants(&c, c.now));
        wg_chase_next(&c);
    }
}
static void on_chase_none(void) { printf("%d", wg_chase_wants(&(wg_chase){ 0 }, (int)num[0])); }

static void say_board(const wg_board *b);
static wg_play play;
static int record;
/* the record; the track is that of route */
static void on_play(void) {
    memset(&play, 0, sizeof play);
    record = (int)num[0];
    route = (wg_route){ .n = 3, .number = { 7, 307, 823 } };
}
/* ready, ms, of how many gates one is chased; it takes 60 s: whether the record is beaten just then, the gates, the record, and whether that is new and since when; chasing the markers of the gate to be flown and of the one after it too */
static void on_play_wait(void) {
    const int now = wg_play_wait(&play, (int)num[0], (int)num[2], 60000, (int64_t)num[1], &record);
    printf("%d %d %d %d %lld", now, play.gates, record, play.beaten, (long long)play.beaten_ms);
    if (play.chase.gates) printf(" %d %d", route.number[play.chase.now], route.number[play.chase.then]);
}
/* marker, verdict, ms at the gate */
static void on_play_pass(void) { wg_play_pass(&play, &route, &(wg_pass){ .number = (int)num[0], .verdict = (int)num[1], .ms = num[2] }); }

/* ms, whether as Chase the Gates, else as Time Attack: what is told of it then */
static void on_play_scene(void) {
    wg_board b;
    wg_scene_make(&play, num[1] ? WG_CHASE : WG_TIME_ATTACK, record, (int64_t)num[0], &b);
    say_board(&b);
}

/* how many lines each of those flown before has below its number */
static void say_rows(const wg_board *b) {
    for (int i = 0; i < WG_RACED && b->raced[i].race.label[0]; i++) printf("%s%d", i ? " " : "", b->raced[i].rows);
}
/* ms: of Time Attack then */
static void on_play_rows(void) {
    wg_board b;
    wg_scene_make(&play, WG_TIME_ATTACK, record, (int64_t)num[0], &b);
    say_rows(&b);
}

/* the gates of each game; a folder: whether they are saved */
static void on_records_save(void) {
    wg_records r = { 0 };
    for (int i = 0; i < WG_GAMES; i++) r.gates[i] = (int)num[i];
    printf("%d", wg_records_save(words[1], &r));
}
/* a folder: as wg_records_load, and the gates of each game */
static void on_records_load(void) {
    wg_records r;
    memset(&r, 0x5a, sizeof r);
    printf("%d", wg_records_load(words[1], &r));
    for (int i = 0; i < WG_GAMES; i++) printf(" %d", r.gates[i]);
}

/* w, h: an empty canvas; where the picture is on it: x0, y0, x1, y1 */
static wg_canvas words_canvas(void) {
    const int w = (int)num[1], h = (int)num[2];
    return (wg_canvas){ calloc((size_t)w * (size_t)h, sizeof(uint32_t)), calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1), w, h };
}
static wg_box words_picture(void) { return (wg_box){ (int)num[3], (int)num[4], (int)num[5], (int)num[6] }; }
/* The box of what is on it, and how many pixels are white and green; it is given back. */
static void say_words(wg_canvas c) {
    const uint32_t *px = c.px;
    const int w = c.w, h = c.h;
    int x0 = w, y0 = h, x1 = -1, y1 = -1, white = 0, green = 0;
    for (int i = 0; i < w * h; i++) {
        const int x = i % w, y = i / w, red = px[i] >> 16 & 255, light = px[i] >> 8 & 255;
        if (!(px[i] >> 24)) continue;
        x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
        y0 = y < y0 ? y : y0; y1 = y > y1 ? y : y1;
        white += red > 200 && light > 200 && px[i] >> 24 == 255;
        green += light > red + 80 && px[i] >> 24 == 255;
    }
    printf("%d %d %d %d %d %d", x0, y0, x1, y1, white, green);
    free(c.px);
    free(c.tiles);
}
/* what is called out, then as words_canvas and words_picture */
static void on_countdown(void) {
    const wg_canvas c = words_canvas();
    wg_countdown_draw((int)num[0], &c, words_picture());
    say_words(c);
}
/* the tone, then as words_canvas and words_picture; the label and the value */
static void on_heading(void) {
    const wg_canvas c = words_canvas();
    wg_told t = { .tone = (int)num[0] };
    snprintf(t.label, sizeof t.label, "%s", words[1]);
    snprintf(t.value, sizeof t.value, "%s", words[2]);
    wg_heading_draw(&t, &c, words_picture());
    say_words(c);
}

/* i, w or e; a text for the log */
static void on_log(void) {
    if (words[1][0] == 'i') wg_log_info("%s %d", words[2], 1);
    if (words[1][0] == 'w') wg_log_warning("%s %d", words[2], 2);
    if (words[1][0] == 'e') wg_log_error("%s %d", words[2], 3);
}

/* a text, and how often it is put into a line with its number: how long the line says it is, and the line */
static void on_long_line(void) {
    static wg_long_line l;
    l = (wg_long_line){ 0 };
    for (int i = 0; i < (int)num[0]; i++) wg_long_line_add(&l, "%s%d", words[1], i);
    printf("%d %s", l.n, l.text);
}

/* errno; w or e; a text: it is told with the reason, and what errno is after it */
static void on_log_why(void) {
    errno = (int)num[0];
    (*words[1] == 'w' ? wg_log_warning_why : wg_log_error_why)("%s %d", words[2], 7);
    printf("%d", errno);
}

/* errno: a text with a character that none can have is told with the reason */
static void on_log_why_broken(void) {
    errno = (int)num[0];
    wg_log_error_why("ab%lc", (wint_t)0x7fffffff);
}

/* the least, the most; a text: every number that comes, until there is none, and what is left */
static void on_whole(void) {
    const char *at = words[1];
    errno = ERANGE;             /* of something before */
    for (long long n; wg_number(&at, (long long)num[0], (long long)num[1], &n) == 0 && *words[1];) { printf("%lld ", n); if (at == words[1]) break; }
    printf("|%s", at);
}

/* the room; a text: what stands there after it was written with its room as a number behind it, and whether what is past the room was left alone */
static void on_written(void) {
    char out[64];
    const size_t room = (size_t)num[0];
    memset(out, '#', sizeof out);
    wg_write(out, room, "%s%d", words[1], (int)room);
    printf("%s|%d", out, out[room] == '#');
}

/* a character that no text can have: glibc, printf(3), EILSEQ */
static void on_written_broken(void) {
    char out[8] = "before";
    wg_write(out, sizeof out, "ab%lc", (wint_t)0xdc00);
    printf("%s|", out);
}

/* a piece that cannot be written, as no character has this number, between two that can: as long_line */
static void on_long_line_broken(void) {
    wg_long_line l = { 0 };
    wg_long_line_add(&l, "ab");
    wg_long_line_add(&l, "x%lc", (wint_t)0x7fffffff);
    wg_long_line_add(&l, "cd");
    printf("%d %s", l.n, l.text);
}

/* ended; the file, value and detail: whether the status was written */
static void on_status(void) {
    remove(words[1]);
    wg_status_say(words[1], "green", words[2], words[3], (int)num[0]);
    printf("%s", access(words[1], F_OK) ? "not written" : "written");
}

static wg_racing racing;

/* the mod's data folder */
/* whether Debug log is on */
static void on_racing(void) {
    memset(&race_flight, 0, sizeof race_flight);
    memset(&racing, 0, sizeof racing);
    printf("%d", wg_racing_open(&racing, words[1], (int)num[0]));
}
/* learn, race, its laps, numbers: waits until the race sees them so, at most 5 s, in pictures without a marker from ms on, or without a picture */
static void on_racing_switched(void) {
    const int64_t end = tgc_mono_ms() + 5000;
    do {
        if (num[5]) wg_racing_lost(&racing, &race_flight, (int64_t)num[4]);
        else wg_racing_see(&racing, &race_flight, (int64_t)num[4]);
        if (racing.now.learn == (int)num[0] && (racing.now.game.kind == WG_RACE) == (int)num[1] && racing.now.game.laps == (int)num[2] && racing.now.numbers == (int)num[3]) break;
        tgc_sleep_ms(5);
    } while (tgc_mono_ms() < end);
    printf("%s", tgc_mono_ms() < end ? "seen" : "not seen");
}
/* A gate is flown at from ms on, 2 m a second, so far beside its middle, from 2.6 m or so many mm to 1.4 m or so many: its marker is still in view */
static void on_racing_near(void) {
    const int gate = (int)num[1] - 1, from = num[3] ? (int)num[3] : 2600, to = num[4] ? (int)num[4] : 1400;
    race_meets(gate);
    for (int t = 0; from - 2 * t >= to; t += 20) {
        race_flight.track[gate] = (wg_track){ .known = 1, .ms = (int64_t)num[0] + t, .pose = { .at = { num[2], 460, from - 2 * t } } };
        wg_racing_see(&racing, &race_flight, (int64_t)num[0] + t);
    }
}
/* the markers of a flight through their gates, from ms on one every 3 s */
static void on_racing_fly(void) {
    int64_t ms = (int64_t)num[0];
    for (int i = 1; num[i]; i++, ms += 3000) {
        const int gate = (int)num[i] - 1;
        wg_gate looks;
        double middle[2], half;
        wg_gate_of(gate + 1, &looks);
        wg_shape_opening(&looks, middle, &half);
        race_meets(gate);
        for (int t = 0; t <= 1000; t += 20) {
            race_flight.track[gate] = (wg_track){ .known = 1, .ms = ms + t, .pose = { .at = { -middle[0], -middle[1], 700 + (1000 - t) * 2 } } };
            wg_racing_see(&racing, &race_flight, ms + t);
        }
        if (num[i + 1]) wg_racing_see(&racing, &race_flight, ms + 1400);
    }
}
/* ms: how often the desk looks for the menu in so long, and how long that really was */
extern atomic_int menu_looks;
static void on_racing_looks(void) {
    const int64_t from = tgc_mono_ms();
    const int before = atomic_load(&menu_looks);
    tgc_sleep_ms((int)num[0]);
    const int looks = atomic_load(&menu_looks) - before;
    printf("%d %d", looks, (int)(tgc_mono_ms() - from));
}
static void on_racing_menu(void) {
    const wg_box *at = wg_racing_menu(&racing);
    if (at) printf("%d %d %d %d", at->x0, at->y0, at->x1, at->y1);
    else printf("closed");
}
/* a settings file; what is in it from now on, by semicolons */
static void on_racing_set(void) {
    FILE *out = fopen(words[1], "w");
    for (char *one; (one = strsep(&words[2], ";"));) if (*one) fprintf(out, "%s\n", one);
    fclose(out);
}
/* whether a game against the clock is chosen, whether the menu is open, ms, without a picture: waits until the race sees it so, at most 5 s, in pictures without a marker at ms */
static void on_racing_game(void) {
    const int64_t end = tgc_mono_ms() + 5000;
    do {
        if (num[3]) wg_racing_lost(&racing, &race_flight, (int64_t)num[2]);
        else wg_racing_see(&racing, &race_flight, (int64_t)num[2]);
        if (wg_game_timed(&racing.now.game) == (int)num[0] && racing.now.menu == (int)num[1]) break;
        tgc_sleep_ms(5);
    } while (tgc_mono_ms() < end);
    printf("%s", tgc_mono_ms() < end ? "seen" : "not seen");
}
/* how long a game is to take, and at, ms: waits until the race sees it so, at most 5 s, in pictures without a marker at that time */
static void on_racing_time(void) {
    const int64_t end = tgc_mono_ms() + 5000;
    do {
        wg_racing_see(&racing, &race_flight, (int64_t)num[1]);
        if (racing.now.game.ms == (int64_t)num[0]) break;
        tgc_sleep_ms(5);
    } while (tgc_mono_ms() < end);
    printf("%s", racing.now.game.ms == (int64_t)num[0] ? "seen" : "not seen");
}
static void on_racing_calls(void) { printf("%d", wg_racing_calls(&racing, (int64_t)num[0])); }
static void say_told(const wg_told *r);
/* ms: what is told over the picture then */
static void on_racing_heading(void) {
    wg_told t;
    if (wg_racing_heading(&racing, (int64_t)num[0], &t)) say_told(&t);
}
static wg_message message;
static void on_message(void) { memset(&message, 0, sizeof message); }
/* what: WG_LEARNING or WG_READY, or 0 */
static void on_message_tell(void) { wg_message_tell(&message, (int)num[0]); }
/* seen, ms, the track's gates: whether something is still to be told or just is, and its words now */
static void on_message_wait(void) {
    wg_told t;
    wg_message_wait(&message, (int)num[0], (int64_t)num[1]);
    const int any = wg_message_words(&message, (int)num[2], &t);
    printf("%d ", message.what != WG_NO_MESSAGE);
    if (any) say_told(&t);
}
static void on_racing_see(void) { wg_racing_see(&racing, &race_flight, (int64_t)num[0]); }
static void on_racing_lost(void) { wg_racing_lost(&racing, &race_flight, (int64_t)num[0]); }
static void on_racing_wait(void) { tgc_sleep_ms((int)num[0]); }
static void on_racing_begin(void) { memset(&race_flight, 0, sizeof race_flight); wg_racing_begin(&racing); }
/* whether a track is needed, how many gates the one there is has, and whether one is being learned */
static void on_racing_track(void) { printf("%s %d%s", wg_racing_needs_track(&racing) ? "needed" : "not needed", wg_racing_gates(&racing), wg_racing_learning(&racing) ? ", learning" : ""); }
static int racing_ended;
/* ms: Show gates is switched off then */
static void on_racing_end(void) {
    wg_racing_close(&racing, (int64_t)num[0]);
    racing_ended = 1;
}
static void on_racing_close(void) { if (!racing_ended) wg_racing_close(&racing, 0); }
static void say_board(const wg_board *b);
/* ms: the gates' numbers shown, the next one's place, and the board */
static void on_racing_shows(void) {
    wg_signs s;
    const int any = wg_racing_signs(&racing, (int64_t)num[0], &s);
    if (!any || !s.numbers) printf("no numbers");
    else for (int i = 0; i < s.numbers; i++) printf("%s%d%s", i ? " " : "", s.track->number[i], i == s.next ? "*" : "");
    if (any && s.finish) printf(", flags");
    wg_board b;
    printf(" / ");
    if (wg_racing_board(&racing, (int64_t)num[0], &b)) say_board(&b);
    else printf("no board");
}

static void say_told(const wg_told *r) {
    static const char *const tones[] = { "", " good", " bad", " low" };
    if (r->label[0]) printf("[%s%s%s%s]", r->label, r->value[0] ? " " : "", r->value, tones[r->tone]);
}
/* of this lap | of those before, | and each race flown before */
static void say_board(const wg_board *b) {
    for (int i = 0; i < WG_ITEMS; i++) {
        if (i == WG_LAST) printf("|");
        say_told(&b->item[i]);
    }
    for (int i = 0; i < WG_RACED; i++) {
        if (b->raced[i].race.label[0]) printf("|");
        say_told(&b->raced[i].race);
        say_told(&b->raced[i].total);
        say_told(&b->raced[i].best);
    }
    if (b->news.label[0]) printf("|");
    say_told(&b->news);
    if (b->then.label[0]) printf("|");
    say_told(&b->then);
}
/* ms: what is told then */
static void on_board(void) {
    wg_board b;
    wg_board_make(&race, (int64_t)num[0], &b);
    say_board(&b);
}

/* ms: of the races then */
static void on_board_rows(void) {
    wg_board b;
    wg_board_make(&race, (int64_t)num[0], &b);
    say_rows(&b);
}

/* where the picture begins, x: an overlay with three races told and no gate */
static void on_overlay(void) {
    static wg_overlay o;
    static wg_flight none;
    static wg_cost cost;
    wg_board b = { 0 };
    for (int i = 0; i < WG_RACED; i++) {
        strcpy(b.raced[i].race.label, "RACE");
        b.raced[i].rows = 2;
    }
    const wg_video v = { .dx = (int)num[0] };
    wg_overlay_place(&o, 1);
    printf("%d", wg_overlay_fit(&o, 1920, 1080));
    wg_overlay_draw(&o, &none, &v, &(wg_shown_race){ .board = &b }, &cost);
}

/* a box, mark: a canvas of 3 x 3 tiles, 40 x 40 pixels, all drawn on, of which those in the box are kept: each tile's mark and how many pixels are on it, then so when the canvas was wiped, drawn on in its middle, and left by what was kept */
static void say_tiles(const wg_canvas *c) {
    for (int k = 0; k < 9; k++) {
        int n = 0;
        for (int i = 0; i < c->w * c->h; i++) n += c->px[i] && i / c->w / WG_TILE * 3 + i % c->w / WG_TILE == k;
        printf("%d:%d ", c->tiles[k], n);
    }
}
static void draw_on(const wg_canvas *c, int from, int to) {
    for (int y = from; y < to; y++) {
        for (int x = from; x < to; x++) c->px[y * c->w + x] = 1;
        wg_canvas_tell(c, y, from, to);
    }
}
static void on_kept(void) {
    uint32_t px[40 * 40] = { 0 };
    uint8_t tiles[9] = { 0 };
    const wg_canvas c = { px, tiles, 40, 40 };
    draw_on(&c, 0, 40);
    wg_canvas_keep(&c, (wg_box){ (int)num[0], (int)num[1], (int)num[2], (int)num[3] }, (uint8_t)num[4]);
    say_tiles(&c);
    wg_canvas_wipe(&c);
    say_tiles(&c);
    draw_on(&c, 16, 32);
    wg_canvas_drop(&c);
    say_tiles(&c);
}

/* a 40 x 40 canvas drawn on all over, of which the tiles in x0, y0, x1, y1 are kept; what is left when x2, y2, x3, y3 is cut out: each pixel of each fourth row and column, and the tiles */
static void on_cut(void) {
    uint32_t px[40 * 40] = { 0 };
    uint8_t tiles[9] = { 0 };
    const wg_canvas c = { px, tiles, 40, 40 };
    draw_on(&c, 0, 40);
    wg_canvas_keep(&c, (wg_box){ (int)num[0], (int)num[1], (int)num[2], (int)num[3] }, 2);
    wg_canvas_cut(&c, (wg_box){ (int)num[4], (int)num[5], (int)num[6], (int)num[7] });
    for (int y = 0; y < 40; y += 4) {
        for (int x = 0; x < 40; x += 4) printf("%c", px[y * 40 + x] ? '#' : '.');
        printf("/");
    }
    int left = 0;
    for (int i = 0; i < 40 * 40; i++) left += px[i] != 0;
    printf(" %d ", left);
    for (int i = 0; i < 9; i++) printf("%d", tiles[i]);
}

/* What is told in a film: each letter is a picture. =: as before; t: the time runs on; b: another best lap; r: one race more was flown, after three none; e: there are news, or no more; y: they are games, of one line, or races again; h: a gate after the next one is told, another one each time, after three none; n: another gate is next; 4, 6, 9: the bars beside the picture are 240 wide, 232, or there are none; w: the left one 240, the right one 144; c: 3 is called out, until the next picture; l: there is a heading until then, L: and nothing else is told; k, K: as c and l, while the menu is open; W: a window as large as the panel is */
typedef struct { int ms, best, races, games, next, news, then, calls, heading, menu, beside, right; } scene;
static const wg_box scene_menu[] = { [1] = { 340, 70, 1580, 1010 }, { 0, 0, 1920, 1080 } };
static const wg_told scene_heading = { "TRACK READY", "3 GATES", WG_GOOD };
static void scene_next(scene *s, char how) {
    s->ms += how == 't';
    s->best += how == 'b';
    if (how == 'r') s->races = (s->races + 1) % (WG_RACED + 1);
    s->next += how == 'n';
    s->news ^= how == 'e';
    s->games ^= how == 'y';
    if (how == 'h') s->then = (s->then + 1) % 4;
    s->calls = how == 'c' || how == 'k' ? 3 : 0;
    s->heading = how == 'l' || how == 'L' || how == 'K';
    s->menu = how == 'W' ? 2 : how == 'k' || how == 'K';
    if (how == '4' || how == '6' || how == '9') s->right = s->beside = how == '4' ? 240 : how == '6' ? 232 : 0;
    if (how == 'w') { s->beside = 240; s->right = 144; }
}
static void scene_tell(wg_told *t, const char *label, const char *form, unsigned n) {
    strcpy(t->label, label);
    snprintf(t->value, sizeof t->value, form, n % 100);
}
static void scene_board(const scene *s, wg_board *b) {
    memset(b, 0, sizeof *b);
    scene_tell(&b->item[WG_LAP], "LAP", "%u", 2);
    scene_tell(&b->item[WG_TIME], "TIME", "4.%02u", (unsigned)s->ms);
    scene_tell(&b->item[WG_NEXT], "NEXT", "%u", (unsigned)s->next);
    scene_tell(&b->item[WG_LAST], "BEST", "6.%02u", (unsigned)s->best);
    if (s->then) scene_tell(&b->then, "THEN", "%u", (unsigned)s->then);
    if (s->news) { strcpy(b->news.label, "NEW BEST LAP"); b->news.tone = WG_GOOD; }
    for (int i = 0; i < s->races; i++) {
        b->raced[i].rows = s->games ? 1 : 2;
        scene_tell(&b->raced[i].race, "RACE", "%u", (unsigned)i + 1);
        scene_tell(&b->raced[i].total, "TOTAL", "2%u.18", (unsigned)i);
        scene_tell(&b->raced[i].best, "BEST LAP", "7.%02u", (unsigned)(s->best + i));
    }
}
/* A gate's glow at picture i, right up to the picture's sides. */
static void scene_glow(const scene *s, const wg_canvas *c, int i) {
    const wg_bead bead[] = { { s->beside, 60 + i % 5 * 150, 20 }, { c->w - s->right, 100 + i % 3 * 200, 20 } };
    wg_neon_tube(c, (wg_box){ s->beside, 0, c->w - s->right, c->h }, bead, 2, 0, 0x0040ff);
}
/* The overlay's buffers are not given back when it is closed: that call crashes in DJI's library (hal.h). It is no leak to tell of. */
#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/lsan_interface.h>
#define NOT_GIVEN_BACK(what) do { __lsan_disable(); what; __lsan_enable(); } while (0)
#else
#define NOT_GIVEN_BACK(what) what
#endif

/* What the panel shows, as the display's stand-in left it; NULL: nothing. */
static uint32_t *panel_px(int w, int h) {
    static uint32_t px[1920 * 1080];
    FILE *f = fopen(getenv("WG_PANE"), "r");
    const size_t n = f ? fread(px, 4, (size_t)w * (size_t)h, f) : 0;
    if (f) fclose(f);
    return n == (size_t)w * (size_t)h ? px : NULL;
}
/* whether the panel shows what this looks like when all of it is drawn from nothing; w: how wide the panel is; told: whether there is a race; i: the glow, less than 0: none */
static int as_new(const scene *s, int w, int told, int i) {
    static uint32_t px[1920 * 1080];
    static uint8_t tiles[WG_TILES(1920) * WG_TILES(1080)];
    static wg_places anew;
    const wg_canvas c = { px, tiles, w, 1080 };
    const size_t size = (size_t)c.w * (size_t)c.h * sizeof *px;
    const uint32_t *is = panel_px(c.w, c.h);
    wg_board b;
    memset(px, 0, size);
    memset(tiles, 0, sizeof tiles);
    memset(&anew, 0, sizeof anew);
    scene_board(s, &b);
    wg_places_begin(&anew, told ? &b : NULL, &c, s->beside, s->right);
    if (i >= 0) scene_glow(s, &c, i);
    const wg_box picture = { s->beside, 0, c.w - s->right, c.h };
    const int covered = s->menu == 2;
    if (!covered) wg_countdown_draw(s->calls, &c, picture);
    if (!covered && s->heading) wg_heading_draw(&scene_heading, &c, picture);
    if (s->menu == 1) for (int y = scene_menu[1].y0; y < scene_menu[1].y1; y++) memset(px + y * w + scene_menu[1].x0, 0, (size_t)(scene_menu[1].x1 - scene_menu[1].x0) * sizeof *px);
    if (told) wg_places_draw(&anew, &b, &c);
    return is && !memcmp(is, px, size);
}

/* pictures: a scene's, and -: no race; x: no picture; o: closed and opened again. For each whether the panel shows it as new. m: a red pixel in the lap's box, the times' and the first race's on the canvas; ?: in which of them it still is, on the canvas and on the panel */
static void on_overlay_film(void) {
    static const int at[3][2] = { { 120, 180 }, { 1800, 70 }, { 120, 280 } };
    static wg_overlay o;
    static wg_flight none;
    static wg_cost cost;
    scene s = { .beside = 240, .right = 240 };
    wg_board b;
    wg_overlay_place(&o, 1);
    for (const char *p = words[1]; *p; p++) {
        if (*p == 'm') { for (int i = 0; i < 3; i++) o.canvas.px[at[i][1] * 1920 + at[i][0]] = 0xffff0000; continue; }
        if (*p == '?') {
            const uint32_t *is = panel_px(1920, 1080);
            for (int i = 0; i < 3; i++) printf("%d%d ", o.canvas.px[at[i][1] * 1920 + at[i][0]] == 0xffff0000, is[at[i][1] * 1920 + at[i][0]] == 0xffff0000);
            continue;
        }
        if (*p == 'o') wg_overlay_close(&o);
        NOT_GIVEN_BACK(wg_overlay_fit(&o, 1920, 1080));
        scene_next(&s, *p);
        scene_board(&s, &b);
        none.w = 1920 - s.beside - s.right;
        none.h = 1080;
        const int told = *p != '-' && *p != 'L';
        if (*p == 'x') wg_overlay_clear(&o, &cost);
        else wg_overlay_draw(&o, &none, &(wg_video){ .dx = s.beside, .w = 1920 - s.beside - s.right }, &(wg_shown_race){ .board = told ? &b : NULL, .heading = s.heading ? &scene_heading : NULL, .menu = s.menu ? &scene_menu[s.menu] : NULL, .calls = s.calls }, &cost);
        printf("%d", as_new(&s, 1920, told && *p != 'x', -1));
    }
}

/* how wide the panel is, at most 1920; a scene's pictures with a glow in each: whether the panel shows it as new */
static void on_glow_film(void) {
    static uint32_t px[1920 * 1080];
    static uint8_t tiles[WG_TILES(1920) * WG_TILES(1080)];
    static wg_places kept;
    static wg_cost cost;
    const wg_canvas c = { px, tiles, (int)num[0], 1080 };
    wg_pane *on = wg_pane_open(c.w, c.h, 1);
    scene s = { .beside = 240, .right = 240 };
    wg_board b;
    for (int i = 0; words[1][i]; i++) {
        scene_next(&s, words[1][i]);
        scene_board(&s, &b);
        wg_canvas_wipe(&c);
        wg_places_begin(&kept, &b, &c, s.beside, s.right);
        scene_glow(&s, &c, i);
        wg_places_draw(&kept, &b, &c);
        wg_pane_show(on, &c, &cost);
        printf("%d", as_new(&s, c.w, 1, i));
    }
}

static wg_places places;
/* A red pixel in the middle of each box as it is kept. */
static void on_places_mark(void) { places.lap.px[WG_LOOK_HIGH / 2][WG_LOOK_WIDE / 2] = places.times.px[WG_LOOK_HIGH / 2][WG_LOOK_WIDE / 2] = 0xffff0000; }

/* the next one of those by commas, into 12 characters; none: it stays empty */
static void take_word(char **from, char *to) {
    const char *is = strsep(from, ",");
    if (is) snprintf(to, 12, "%s", is);
}

/* w, h, the bar beside the picture, a part of the canvas, x0, x1, y0, y1, or none; for the first three items and the others each one's label, value and tone, by commas; what is on the canvas before; for each race label and value of its number, its whole time and its best lap, by commas; the news, or as THEN,3 the gate after the next one; a race called GAME has one line: what is on it then in its left half, then in its right one, with a number for how that looks; of a part instead for each x what is written there, V: a value, l: a label. The boxes stay for the next one. */
static void on_places(void) {
    const int w = (int)num[0], h = (int)num[1];
    wg_board b = { 0 };
    for (int i = 0; i < WG_ITEMS; i++) {
        wg_told *r = &b.item[i];
        char **from = &words[1 + i / WG_LAST];
        const char *label = strsep(from, ","), *value = strsep(from, ","), *tone = strsep(from, ",");
        if (!tone) continue;
        snprintf(r->label, sizeof r->label, "%s", label);
        snprintf(r->value, sizeof r->value, "%s", value);
        r->tone = atoi(tone);
    }
    for (int i = 0; i < WG_RACED; i++) for (int k = 0; k < 3; k++) {
        wg_told *is[] = { &b.raced[i].race, &b.raced[i].total, &b.raced[i].best };
        take_word(&words[4], is[k]->label);
        take_word(&words[4], is[k]->value);
        b.raced[i].rows = strcmp(b.raced[i].race.label, "GAME") ? 2 : 1;
    }
    if (words[5] && !strncmp(words[5], "THEN,", 5)) {
        strcpy(b.then.label, "THEN");
        snprintf(b.then.value, sizeof b.then.value, "%s", words[5] + 5);
    }
    else if (words[5] && words[5][0]) {
        snprintf(b.news.label, sizeof b.news.label, "%s", words[5]);
        b.news.tone = WG_GOOD;
    }
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    const wg_canvas c = { px, tiles, w, h };
    for (int i = 0; i < w * h; i++) px[i] = (uint32_t)strtoul(words[3], NULL, 16);
    places.stay = 0;            /* on another canvas */
    wg_places_begin(&places, &b, &c, (int)num[2], (int)num[2]);
    wg_places_draw(&places, &b, &c);
    for (int x = (int)num[3]; num[5] && x < (int)num[4]; x++) {
        int most = 0;
        for (int y = (int)num[5]; y < (int)num[6]; y++) most = px[y * w + x] >> 24 == 255 && (int)(px[y * w + x] >> 8 & 255) > most ? (int)(px[y * w + x] >> 8 & 255) : most;
        printf("%c", most > 200 ? 'V' : most > 150 ? 'l' : '.');
    }
    for (int side = 0; side < 2 && !num[5]; side++) {
        int n = 0, red = 0, green = 0, white = 0, amber = 0, x0 = w, y0 = h, x1 = -1, y1 = -1;
        uint32_t look = 0;
        for (int i = 0; i < w * h; i++) {
            const int x = i % w, y = i / w, r = px[i] >> 16 & 255, g = px[i] >> 8 & 255, blue = px[i] & 255;
            if (x * 2 / w == side) look = look * 31 + px[i];
            if (!(px[i] >> 24) || x * 2 / w != side) continue;
            n++;
            red += r > g + 80;
            green += g > r + 80;
            white += r > 200 && g > 200 && blue > 200;
            amber += r > 200 && g > 140 && g < 200 && blue < 100;
            x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
            y0 = y < y0 ? y : y0; y1 = y > y1 ? y : y1;
        }
        printf("%s%d %d %d %d %d %d %d %d %u %d", side ? " " : "", n, red, green, white, x0, y0, x1, y1, look, amber);
    }
    free(px);
    free(tiles);
}

/* ms, dx, dy, w, h, next, whether the first is the finish, how many gates from the first on have their number; the track's markers: what stands above the flight's gates, on a canvas */
static void on_numbers(void) {
    const double v[8] = { num[0], num[1], num[2], num[3], num[4], num[5], num[6], num[7] };
    const int w = (int)v[3], h = (int)v[4];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    const wg_canvas c = { px, tiles, w, h };
    numbers(words[1]);
    take_route();
    wg_numbers_draw(&flight, (int64_t)v[0], &(wg_signs){ &route, (int)v[7], (int)v[5], (int)v[6] }, &c, (int)v[1], (int)v[2]);
    say_canvas(&c);
    free(px);
    free(tiles);
}

/* w, h; tiles, and tiles again: the parts of them */
static void on_runs(void) {
    const int w = (int)num[0], h = (int)num[1], n = WG_TILES(w) * WG_TILES(h);
    uint8_t a[32], b[32];
    for (int i = 0; i < n; i++) { a[i] = (uint8_t)num[2 + i]; b[i] = (uint8_t)num[2 + n + i]; }
    wg_box r;
    for (int i = 0, k = 0; wg_tiles_run(a, b, w, h, &i, &r); k++) printf("%s%d %d %d %d", k ? " " : "", r.x0, r.y0, r.x1, r.y1);
}

/* w, h, stride, then the bytes of a picture: it at half its size */
static void on_half(void) {
    const int w = (int)num[0], h = (int)num[1], stride = (int)num[2];
    uint8_t px[256], half[64];
    for (int i = 0; i < stride * h; i++) px[i] = (uint8_t)num[3 + i];
    wg_half(px, stride, w, h, half);
    for (int i = 0; i < (w / 2) * (h / 2); i++) printf("%s%d", i ? " " : "", half[i]);
}

/* As draw: how many solid pixels. */
static void on_solid(void) {
    const int w = (int)num[3], h = (int)num[4];
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    int solid = 0;
    wg_tubes_draw(&flight, (int64_t)num[0], &(wg_canvas){ px, tiles, w, h }, (int)num[1], (int)num[2]);
    for (int i = 0; i < w * h; i++) solid += px[i] >> 24 > 240;
    printf("%d", solid);
    free(px);
    free(tiles);
}

/* ms, x, y: whether that pixel of a 1440 x 1080 picture is solid */
static void on_lit(void) {
    static uint32_t px[1440 * 1080];
    static uint8_t tiles[WG_TILES(1440) * WG_TILES(1080)];
    const wg_canvas c = { px, tiles, 1440, 1080 };
    wg_tubes_draw(&flight, (int64_t)num[0], &c, 0, 0);
    printf("%d", px[(int)num[2] * 1440 + (int)num[1]] >> 24 > 240);
    wg_canvas_wipe(&c);
}

/* As draw: how many pieces the solid pixels are in, those side by side or one above the other being one. */
static void on_pieces(void) {
    const int w = (int)num[3], h = (int)num[4], step[] = { 1, -1, w, -w };
    uint32_t *px = calloc((size_t)w * (size_t)h, 4);
    uint8_t *tiles = calloc((size_t)WG_TILES(w) * (size_t)WG_TILES(h), 1);
    int *todo = malloc((size_t)w * (size_t)h * sizeof *todo), pieces = 0;
    wg_tubes_draw(&flight, (int64_t)num[0], &(wg_canvas){ px, tiles, w, h }, (int)num[1], (int)num[2]);
    for (int i = 0; i < w * h; i++) {
        if (px[i] >> 24 <= 240) continue;
        pieces++;
        px[i] = 0;
        int n = 0;
        for (todo[n++] = i; n;) {
            const int at = todo[--n];
            for (int k = 0; k < 4; k++) {
                const int to = at + step[k];
                if (to < 0 || to >= w * h || (k < 2 && to / w != at / w) || px[to] >> 24 <= 240) continue;
                px[to] = 0;
                todo[n++] = to;
            }
        }
    }
    printf("%d", pieces);
    free(todo);
    free(px);
    free(tiles);
}

/* marker, fov, noise, aside, turned, mm, w, h (none: a sharp camera's 1440 x 1080); the file to write its bytes to */
static void on_marker_picture(void) {
    view_camera cam = num[6] ? (view_camera){ (int)num[6], (int)num[7], num[1], 0, 0, num[2] } : (view_camera){ 1440, 1080, num[1], 0.7, 0.7, num[2] };
    picture im = view_sheet(&cam, (int)num[0], TG_GATE_MARKER_MM, num[5], num[3], num[4], 1);
    FILE *out = fopen(words[1], "w");
    fwrite(im.px, (size_t)im.w, (size_t)im.h, out);
    printf("%d", fclose(out));
    free(im.px);
}

/* w, h; the file: its first marker's number and middle */
static void on_middle(void) {
    wg_mark m;
    if (find_in((int)num[0], (int)num[1], (wg_box){ 0, 0, (int)num[0], (int)num[1] }, words[1], &m, 1))
        printf("%d %.2f %.2f", m.number, (m.corner[0][0] + m.corner[1][0] + m.corner[2][0] + m.corner[3][0]) / 4, (m.corner[0][1] + m.corner[1][1] + m.corner[2][1] + m.corner[3][1]) / 4);
}

/* w, h; the file: a marker found in it at half its size: its number and corners, and how far each is from where it is at full size, at most */
static void on_find_half(void) {
    const int w = (int)num[0], h = (int)num[1];
    uint8_t *px = malloc((size_t)w * (size_t)h), *half = malloc((size_t)w * (size_t)h / 4);
    FILE *in = fopen(words[1], "rb");
    wg_finder *finder = wg_finder_open(1);
    wg_mark whole, m;
    double most = 0;
    if (fread(px, 1, (size_t)w * (size_t)h, in) != (size_t)w * (size_t)h || wg_find(finder, px, w, h, w, &whole, 1) != 1) printf("none");
    else if (wg_half(px, w, w, h, half), wg_find_half(finder, half, w / 2, h / 2, &m, 1) != 1) printf("none at half");
    else {
        for (int k = 0; k < 4; k++) most = fmax(most, hypot(m.corner[k][0] - whole.corner[k][0], m.corner[k][1] - whole.corner[k][1]));
        printf("%d %.2f", m.number, most);
    }
    wg_finder_close(finder);
    fclose(in);
    free(px);
    free(half);
}

/* w, h, lens; the file: its first marker's turn and place */
static void on_stands(void) {
    const wg_lens l = lens(num + 2);
    wg_mark m;
    wg_pose p[2];
    double e[2], at[4][2];
    if (!find_in((int)num[0], (int)num[1], (wg_box){ 0, 0, (int)num[0], (int)num[1] }, words[1], &m, 1)) return;
    wg_mark_corners(0, 0, TG_GATE_MARKER_MM, at);
    if (wg_pose_find(&l, at, m.corner, 4, p, e)) return;
    say(p[0].turn, 6);
}

/* w, h, a box in it; the file: the markers there */
static void on_find(void) {
    wg_mark m[WG_MARKS];
    int n = find_in((int)num[0], (int)num[1], (wg_box){ (int)num[2], (int)num[3], (int)num[4], (int)num[5] }, words[1], m, WG_MARKS);
    for (int i = 0; i < n; i++) printf("%s%d", i ? " " : "", m[i].number);
}

/* w, h, lens, pose; the file */
static void on_page_picture(void) {
    page_picture((int)num[0], (int)num[1], num + 2, num + 8, words[1]);
    printf("0");
}

/* w, h */
static void on_begin(void) {
    wg_calibration_begin(&cal, (int)num[0], (int)num[1]);
}

/* lens, pose, noise, how many of its markers, ms */
static void on_page(void) {
    wg_lens l = lens(num);
    wg_pose p = wg_pose_of(num + 6);
    wg_mark m[WG_PAGE_MARKS];
    int all = page_marks(&l, &p, num[12], &seed, m), n = 0;
    for (int i = 0; i < all && n < (int)num[13]; i++) {
        int in = 1;                     /* a marker that is partly outside is not found */
        for (int k = 0; k < 4; k++) in &= m[i].corner[k][0] >= 0 && m[i].corner[k][1] >= 0 && m[i].corner[k][0] < cal.w && m[i].corner[k][1] < cal.h;
        if (in) m[n++] = m[i];
    }
    int todo = wg_calibration_see(&cal, m, n, (int64_t)num[14]);
    printf("%d %d", todo, cal.n);
}

static void on_next(void) {
    printf("%d", cal.next);
}

static void on_distance(void) {
    printf("%d", cal.distance_pct);
}

/* ms; a picture's file, of the size of "begin" */
static void on_page_seen(void) {
    uint8_t *px = malloc((size_t)cal.w * (size_t)cal.h);
    FILE *in = fopen(words[1], "r");
    wg_finder *finder = wg_finder_open(2);
    wg_mark m[WG_PAGE_MARKS];
    if (px && in && finder && fread(px, (size_t)cal.w, (size_t)cal.h, in) == (size_t)cal.h) {
        int todo = wg_calibration_see(&cal, m, wg_find(finder, px, cal.w, cal.h, cal.w, m, WG_PAGE_MARKS), (int64_t)num[0]);
        printf("%d %d", todo, cal.n);
    }
    if (finder) wg_finder_close(finder);
    if (in) fclose(in);
    free(px);
}

/* seen, fresh, next, what is to be done, distance: the colour of each part's frame, or 0, and the card's first and last row; over a 4:3 picture on a panel of 1920 x 1080 */
static void on_guide(void) {
    enum { ACROSS = TG_CALIBRATION_PARTS_ACROSS, DOWN = TG_CALIBRATION_PARTS_DOWN };
    const wg_video v = { .panel_w = TG_UI_W, .panel_h = TG_UI_H, .w = 1440, .h = 1080, .dx = 240 };
    const wg_guide g = { (unsigned)num[0], (unsigned)num[1], (int)num[2], (int)num[3], (int)num[4] };
    tg_ui *ui = tg_ui_open_canvas("test");
    if (!ui) return;
    wg_guide_draw(ui, &v, &g);
    const uint32_t *px = tg_ui_pixels(ui);
    for (int i = 0; i < ACROSS * DOWN; i++) {       /* on the frame's left side, where the card never is */
        const int x = v.dx + i % ACROSS * v.w / ACROSS, y = i / ACROSS * v.h / DOWN + (i / ACROSS == DOWN - 1 ? 60 : 300);
        uint32_t most = 0;
        for (int k = 0; k < 12; k++) most = px[y * TG_UI_W + x + k] > most ? px[y * TG_UI_W + x + k] : most;
        printf("%u ", most);
    }
    int first = -1, last = -1;                      /* the longest run of solid rows: a frame's line is a short one */
    for (int y = 0, from = 0; y < TG_UI_H; y++) {
        if (px[y * TG_UI_W + TG_UI_W / 2 + 40] >> 24 < 0xe0) from = y + 1;
        else if (y - from > last - first) { first = from; last = y; }
    }
    printf("%d %d", first, last);
    tg_ui_close(ui);
}

/* a gate's places: its preview on 864 x 280: the marker read in it, the box of the pixels in the tube's strength that are not the sheet's, the colour of the one with the least white, and the marker's top and bottom */
static void on_preview(void) {
    enum { W = 864, H = 280 };
    static uint32_t px[W * H];
    static uint8_t tiles[WG_TILES(W) * WG_TILES(H)], grey[W * H];
    wg_course one = { .n = 1 };
    for (int p = 0; p < WG_PICKS; p++) one.gate[0].pick[p] = (int)num[p];
    memset(px, 0, sizeof px);
    wg_preview_draw(&(wg_canvas){ px, tiles, W, H }, &one, 0);
    int x0 = W, y0 = H, x1 = -1, y1 = -1;
    uint32_t colour = 0, least = UINT32_MAX;
    for (int i = 0; i < W * H; i++) {
        const uint32_t rgb = px[i] & 0xffffff;
        grey[i] = px[i] >> 24 == 255 ? (uint8_t)rgb : 128;
        if (px[i] >> 24 != 255 || rgb == 0 || rgb == 0xffffff) continue;
        x0 = i % W < x0 ? i % W : x0; x1 = i % W > x1 ? i % W : x1;
        y0 = i / W < y0 ? i / W : y0; y1 = i / W > y1 ? i / W : y1;
        const uint32_t light = (rgb >> 16) + (rgb >> 8 & 255) + (rgb & 255);
        if (light < least) { least = light; colour = rgb; }
    }
    wg_finder *finder = wg_finder_open(1);
    wg_mark m[1] = { { 0 } };
    const int n = finder ? wg_find(finder, grey, W, H, W, m, 1) : 0;
    if (finder) wg_finder_close(finder);
    printf("%d %d %d %d %d %u %.1f %.1f", n ? m[0].number : 0, x0, y0, x1, y1, colour, m[0].corner[2][1], m[0].corner[0][1]);
}
/* what is to be done; x0, y0, x1, y1: the drone drawn there on 600 x 400: pixels lit, those outside, those in the arrow's green, their middle */
static void on_drone(void) {
    enum { W = 600, H = 400 };
    static uint32_t px[W * H];
    static uint8_t tiles[WG_TILES(W) * WG_TILES(H)];
    const wg_canvas c = { px, tiles, W, H };
    const wg_box in = { (int)num[1], (int)num[2], (int)num[3], (int)num[4] };
    int lit = 0, outside = 0, green = 0;
    double x = 0, y = 0;
    wg_drone_draw(&c, in, (int)num[0]);
    for (int i = 0; i < W * H; i++) {
        const int solid = px[i] >> 24 == 255;
        lit += solid;
        outside += px[i] && (i % W < in.x0 || i % W >= in.x1 || i / W < in.y0 || i / W >= in.y1);
        if (!solid || (px[i] >> 8 & 255) < (px[i] >> 16 & 255) + 40 || (px[i] >> 8 & 255) < (px[i] & 255) + 40) continue;
        green++;
        x += i % W;
        y += i / W;
    }
    printf("%d %d %d %.1f %.1f", lit, outside, green, green ? x / green : 0, green ? y / green : 0);
}
static void on_lens(void) {
    wg_lens l;
    wg_fitted how;
    if (wg_calibration_lens(&cal, &l, &how) < 0) printf("none");
    else { say(&l.fx, 6); printf(" "); say(&how.error, 1); }
}

/* The number the next file opened gets, the lowest free one (POSIX, dup): the same again when all opened since are closed. */
static void on_next_file(void) {
    const int fd = dup(STDIN_FILENO);
    printf("%d", fd);
    close(fd);
}

static void on_lens_flown(void) { printf("%s", wg_lens_flown()); }

/* w, h, lens; the folder, the lens's name */
static void on_save(void) {
    wg_lens l = lens(num + 2);
    printf("%d", wg_lens_save(words[1], words[2], num[0], num[1], &l));
}

/* w, h; the folder, the lens's name */
static void on_load(void) {
    wg_lens l;
    double size[2];
    int r = wg_lens_load(words[1], words[2], size, &l);
    if (r > 0 && wg_lens_scale(&l, size[0], size[1], num[0], num[1], &l) < 0) r = -2;
    printf("%d", r);
    if (r > 0) { printf(" "); say(&l.fx, 6); }
}

static const struct { const char *name; void (*run)(void); } COMMANDS[] = {
    { "pixel", on_pixel },
    { "ray", on_ray },
    { "scale", on_scale },
    { "line", on_line },
    { "pose", on_pose },
    { "corners", on_corners },
    { "number", on_number },
    { "shape", on_shape },
    { "camera", on_camera }, { "opening", on_opening }, { "trail_begin", on_trail_begin }, { "sight", on_sight }, { "back", on_back }, { "path", on_path }, { "line_when", on_line_when }, { "learn", on_learn }, { "route_save", on_route_save }, { "route_load", on_route_load }, { "laps", on_laps }, { "flown", on_flown }, { "landed", on_landed }, { "route", on_route }, { "race_begin", on_race_begin }, { "race", on_race }, { "race_time", on_race_time },
    { "forget", on_forget },
    { "see", on_see },
    { "at", on_at },
    { "neon", on_neon },
    { "usual", on_usual },
    { "busy", on_busy },
    { "usual_told", on_usual_told },
    { "switch_on", on_switch_on },
    { "switch", on_switch },
    { "markers", on_markers },
    { "follows", on_follows },
    { "searches", on_searches },
    { "pace", on_pace }, { "with_gate", on_with_gate }, { "queued", on_queued }, { "waited", on_waited }, { "round", on_round }, { "most", on_most }, { "parts", on_parts }, { "others", on_others }, { "due", on_due }, { "known", on_known }, { "gate_parts", on_gate_parts }, { "others_left", on_others_left }, { "pace_steps", on_pace_steps },
    { "ar", on_ar },
    { "ar_start", on_ar_start },
    { "pane_open", on_pane_open },
    { "pane_show", on_pane_show },
    { "pane_close", on_pane_close },
    { "video", on_video },
    { "memory", on_memory },
    { "panel", on_panel },
    { "panel_later", on_panel_later },
    { "torn", on_torn },
    { "torn_rows", on_torn_rows },
    { "look", on_look },
    { "widest", on_widest },
    { "flight", on_flight },
    { "marker", on_marker },
    { "hold_cost", on_hold_cost },
    { "windows", on_windows },
    { "part", on_part },
    { "draw", on_draw }, { "pieces", on_pieces }, { "solid", on_solid }, { "panel_half", on_panel_half }, { "panel_small", on_panel_small }, { "turn", on_turn }, { "track_turn", on_track_turn }, { "searched", on_searched }, { "search_share", on_search_share }, { "torn_look", on_torn_look }, { "followed", on_followed }, { "runs", on_runs }, { "letter", on_letter }, { "letter_width", on_letter_width }, { "text", on_text }, { "box", on_box }, { "stamp", on_stamp }, { "race_new", on_race_new }, { "race_learn", on_race_learn }, { "race_land", on_race_land }, { "race_of", on_race_of }, { "race_wait", on_race_wait }, { "race_give_up", on_race_give_up }, { "log", on_log }, { "game", on_game }, { "menu", on_menu }, { "chase", on_chase }, { "chase_none", on_chase_none }, { "play", on_play }, { "play_wait", on_play_wait }, { "play_pass", on_play_pass }, { "play_scene", on_play_scene }, { "play_rows", on_play_rows }, { "records_save", on_records_save }, { "records_load", on_records_load }, { "timed_film", on_timed_film }, { "countdown", on_countdown }, { "heading", on_heading }, { "message", on_message }, { "message_tell", on_message_tell }, { "message_wait", on_message_wait }, { "long_line", on_long_line }, { "long_line_broken", on_long_line_broken }, { "log_why", on_log_why }, { "log_why_broken", on_log_why_broken }, { "whole", on_whole }, { "written", on_written }, { "written_broken", on_written_broken }, { "status", on_status }, { "racing", on_racing }, { "racing_switched", on_racing_switched }, { "racing_fly", on_racing_fly }, { "racing_near", on_racing_near }, { "racing_see", on_racing_see }, { "racing_end", on_racing_end }, { "racing_game", on_racing_game }, { "racing_time", on_racing_time }, { "racing_calls", on_racing_calls }, { "racing_heading", on_racing_heading }, { "racing_set", on_racing_set }, { "racing_menu", on_racing_menu }, { "racing_looks", on_racing_looks }, { "racing_lost", on_racing_lost }, { "racing_begin", on_racing_begin }, { "racing_wait", on_racing_wait }, { "racing_close", on_racing_close }, { "racing_track", on_racing_track }, { "racing_shows", on_racing_shows }, { "race_pass", on_race_pass }, { "board", on_board }, { "board_rows", on_board_rows }, { "places", on_places }, { "overlay", on_overlay }, { "overlay_film", on_overlay_film }, { "glow_film", on_glow_film }, { "kept", on_kept }, { "cut", on_cut }, { "places_mark", on_places_mark }, { "numbers", on_numbers }, { "find_half", on_find_half }, { "half", on_half }, { "lit", on_lit },
    { "marker_picture", on_marker_picture },
    { "middle", on_middle },
    { "find", on_find },
    { "stands", on_stands },
    { "page_picture", on_page_picture },
    { "begin", on_begin },
    { "page", on_page },
    { "distance", on_distance },
    { "next", on_next },
    { "guide", on_guide },
    { "page_seen", on_page_seen },
    { "lens", on_lens },
    { "drone", on_drone },
    { "preview", on_preview },
    { "next_file", on_next_file },
    { "lens_flown", on_lens_flown },
    { "save", on_save },
    { "load", on_load },
};
enum { COMMANDS_N = sizeof COMMANDS / sizeof *COMMANDS };

static void run(const char *name) {
    for (int i = 0; i < COMMANDS_N; i++) if (!strcmp(name, COMMANDS[i].name)) { COMMANDS[i].run(); return; }
    printf("?");
}

/* What ThreadSanitizer (TG_TSAN, built.ts) is not to tell of: the platform's log counts its lines without a lock. */
const char *__tsan_default_suppressions(void);
const char *__tsan_default_suppressions(void) { return "race_top:tgc_vlog\n"; }

int main(void) {
    static char line[65536];
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\n")] = 0;
        char *rest = line, *cmd = strsep(&rest, "\t");
        for (int i = 0; i < WORDS; i++) words[i] = rest ? strsep(&rest, "\t") : "";
        numbers(words[0]);
        run(cmd);
        puts("");
        fflush(stdout);
    }
    free(canvas.px);
    free(canvas.tiles);
    return 0;
}

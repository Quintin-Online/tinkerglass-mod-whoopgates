// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/markers/pose.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "lens/fit.h"

typedef struct { const wg_lens *lens; const double (*on_sheet)[2], (*pixels)[2]; int n; } sight;

double wg_dot(const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void cross(const double a[3], const double b[3], double out[3]) {
    for (int i = 0; i < 3; i++) out[i] = a[(i + 1) % 3] * b[(i + 2) % 3] - a[(i + 2) % 3] * b[(i + 1) % 3];
}
static int unit(double a[3]) {
    double l = sqrt(wg_dot(a, a));
    if (!(l > 1e-9)) return -1;
    for (int i = 0; i < 3; i++) a[i] /= l;
    return 0;
}

double wg_turn_size(const double turn[3]) { return sqrt(wg_dot(turn, turn)); }

/* Rodrigues' formula */
void wg_turn(const double turn[3], const double in[3], double out[3]) {
    double angle = wg_turn_size(turn), s = angle > 1e-9 ? sin(angle) / angle : 1, c = angle > 1e-9 ? (1 - cos(angle)) / (angle * angle) : 0.5;
    double once[3], twice[3];
    cross(turn, in, once);
    cross(turn, once, twice);
    for (int i = 0; i < 3; i++) out[i] = in[i] + s * once[i] + c * twice[i];
}

/* A turn's quaternion: its real part; half: the others. */
static double quaternion(const double turn[3], double half[3]) {
    const double angle = wg_turn_size(turn), share = angle > 1e-9 ? sin(angle / 2) / angle : 0.5;
    for (int i = 0; i < 3; i++) half[i] = turn[i] * share;
    return cos(angle / 2);
}

/* The turn of a quaternion, less than a whole one. */
static void turn_from(double real, const double half[3], double turn[3]) {
    const double side = wg_turn_size(half), angle = 2 * atan2(side, real);
    for (int i = 0; i < 3; i++) turn[i] = side > 1e-12 ? half[i] / side * angle : 0;
}

void wg_turn_after(const double by[3], const double turn[3], double out[3]) {
    double p[3], q[3], r[3];
    const double a = quaternion(by, p), b = quaternion(turn, q);
    cross(p, q, r);
    for (int i = 0; i < 3; i++) r[i] += a * q[i] + b * p[i];
    turn_from(a * b - wg_dot(p, q), r, out);
}

/* the turn that brings the axes to the columns of m; the way back over a quaternion holds up to half a turn */
static void turn_of(const double m[3][3], double turn[3]) {
    double t = m[0][0] + m[1][1] + m[2][2], q[4];
    if (t > 0) {
        double s = 2 * sqrt(t + 1);
        q[0] = s / 4;
        for (int i = 0; i < 3; i++) q[i + 1] = (m[(i + 2) % 3][(i + 1) % 3] - m[(i + 1) % 3][(i + 2) % 3]) / s;
    } else {
        int i = m[1][1] > m[0][0] ? 1 : 0;
        if (m[2][2] > m[i][i]) i = 2;
        int j = (i + 1) % 3, k = (i + 2) % 3;
        double s = 2 * sqrt(fmax(1 + m[i][i] - m[j][j] - m[k][k], 0));
        q[0] = (m[k][j] - m[j][k]) / s;
        q[i + 1] = s / 4;
        q[j + 1] = (m[j][i] + m[i][j]) / s;
        q[k + 1] = (m[k][i] + m[i][k]) / s;
    }
    turn_from(q[0], q + 1, turn);
}

wg_pose wg_pose_of(const double p[6]) { return (wg_pose){ { p[0], p[1], p[2] }, { p[3], p[4], p[5] } }; }

void wg_pose_point(const wg_pose *p, const double on_sheet[3], double point[3]) {
    wg_turn(p->turn, on_sheet, point);
    for (int i = 0; i < 3; i++) point[i] += p->at[i];
}

void wg_pose_turn(wg_pose *p, const double turn[3]) {
    double at[3];
    wg_turn(turn, p->at, at);
    memcpy(p->at, at, sizeof at);
    wg_turn_after(turn, p->turn, p->turn);
}

void wg_pose_camera(const wg_pose *p, double on_sheet[3]) {
    double back[3], away[3];
    for (int i = 0; i < 3; i++) { back[i] = -p->turn[i]; away[i] = -p->at[i]; }
    wg_turn(back, away, on_sheet);
}

void wg_pose_errors(const wg_lens *l, const wg_pose *p, const double (*on_sheet)[2], const double (*pixels)[2], int n, double *errors) {
    for (int i = 0; i < n; i++) {
        double point[3], pixel[2];
        wg_pose_point(p, (double[3]){ on_sheet[i][0], on_sheet[i][1], 0 }, point);
        wg_lens_pixel(l, point, pixel);
        for (int k = 0; k < 2; k++) *errors++ = pixel[k] - pixels[i][k];
    }
}

static void errors(const double *p, double *e, const void *about) {
    const sight *s = about;
    const wg_pose pose = wg_pose_of(p);
    wg_pose_errors(s->lens, &pose, s->on_sheet, s->pixels, s->n, e);
}

/* One of a homography's numbers is left at 1: what it does to 0, 0 of the sheet, which is in front of the camera. */
#define FREE 8
typedef struct { const double (*pair)[4]; int n; } pairs;

/* How far the homography is from bringing each pair's first two numbers to its last two, times the depth: so it is a straight line in p. */
static void misses(const double *p, double *e, const void *about) {
    const pairs *s = about;
    for (int i = 0; i < s->n; i++) {
        const double x = s->pair[i][0], y = s->pair[i][1], depth = p[6] * x + p[7] * y + 1;
        for (int k = 0; k < 2; k++) {
            const double *row = p + (ptrdiff_t)3 * k;
            *e++ = row[0] * x + row[1] * y + row[2] - s->pair[i][2 + k] * depth;
        }
    }
}

/* A first pose from the homography, as seen by a camera without bending that looks straight at the points:
 * m's columns are the sheet's axes in that camera, at the sheet's middle in it. view: that camera's axes. */
static int first(const sight *s, double view[3][3], double m[3][3], double at[3]) {
    double rays[s->n][3], mid[3] = { 0, 0, 0 };
    for (int i = 0; i < s->n; i++) {
        if (wg_lens_ray(s->lens, s->pixels[i], rays[i]) < 0) return -1;
        for (int k = 0; k < 3; k++) mid[k] += rays[i][k];
    }
    if (unit(mid) < 0) return -1;
    memcpy(view[2], mid, sizeof mid);
    cross((double[3]){ 0, 1, 0 }, mid, view[0]);
    if (unit(view[0]) < 0) return -1;
    cross(view[2], view[0], view[1]);
    double pair[s->n][4];
    double size = 0;
    for (int i = 0; i < s->n; i++) size = fmax(size, hypot(s->on_sheet[i][0], s->on_sheet[i][1]));
    for (int i = 0; i < s->n; i++) {
        double z = wg_dot(view[2], rays[i]);
        if (z < 0.05) return -1;
        pair[i][0] = s->on_sheet[i][0] / size;
        pair[i][1] = s->on_sheet[i][1] / size;
        pair[i][2] = wg_dot(view[0], rays[i]) / z;
        pair[i][3] = wg_dot(view[1], rays[i]) / z;
    }
    double h[FREE + 1] = { [FREE] = 1 };
    if (wg_fit(h, FREE, 2 * s->n, misses, &(pairs){ pair, s->n }, NULL) < 0) return -1;
    double c[3][3];                             /* h's columns */
    for (int k = 0; k < 3; k++) for (int r = 0; r < 3; r++) c[k][r] = h[3 * r + k];
    double across[3], along[3], away[3];
    cross(c[0], c[1], away);
    if (unit(away) < 0) return -1;              /* else neither of the two is nothing */
    const double scale = sqrt(sqrt(wg_dot(c[0], c[0]) * wg_dot(c[1], c[1])));
    for (int r = 0; r < 3; r++) at[r] = c[2][r] / scale * size;
    memcpy(across, c[0], sizeof across);
    unit(across);
    cross(away, across, along);
    for (int r = 0; r < 3; r++) { m[r][0] = across[r]; m[r][1] = along[r]; m[r][2] = away[r]; }
    return 0;
}

/* The sheet tilted the other way: what its axes have of the line of sight changes sign. */
static void other_way(double m[3][3]) {
    double a[3] = { m[0][0], m[1][0], -m[2][0] }, b[3] = { m[0][1], m[1][1], -m[2][1] }, c[3];
    cross(a, b, c);
    for (int r = 0; r < 3; r++) { m[r][0] = a[r]; m[r][1] = b[r]; m[r][2] = c[r]; }
}

int wg_pose_find(const wg_lens *l, const double (*on_sheet)[2], const double (*pixels)[2], int n, wg_pose out[2], double error[2]) {
    const sight s = { l, on_sheet, pixels, n };
    double view[3][3], m[3][3], at[3];
    if (first(&s, view, m, at) < 0) return -1;
    int good = 0;
    for (int way = 0; way < 2; way++, other_way(m)) {
        double real[3][3], p[6];
        for (int r = 0; r < 3; r++) {
            for (int k = 0; k < 3; k++) real[r][k] = view[0][r] * m[0][k] + view[1][r] * m[1][k] + view[2][r] * m[2][k];
            p[3 + r] = view[0][r] * at[0] + view[1][r] * at[1] + view[2][r] * at[2];
        }
        turn_of(real, p);
        double e = wg_fit(p, 6, 2 * n, errors, &s, NULL);
        if (e < 0) continue;
        memcpy(out[good].turn, p, sizeof out->turn);
        memcpy(out[good].at, p + 3, sizeof out->at);
        error[good++] = e;
    }
    if (!good) return -1;
    if (good == 1) { out[1] = out[0]; error[1] = error[0]; }
    else if (error[1] < error[0]) {
        wg_pose p = out[0];
        double e = error[0];
        out[0] = out[1]; error[0] = error[1];
        out[1] = p; error[1] = e;
    }
    return 0;
}

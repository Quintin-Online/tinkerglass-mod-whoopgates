// SPDX-License-Identifier: AGPL-3.0-or-later
#include "lens/lens.h"

#include <math.h>

#define ANGLE_MAX 2.2           /* radians from the middle: more than any drone's lens sees */
#define SLOPE_MIN 0.05          /* below it the picture folds back */

double wg_lens_bend(const wg_lens *l, double a) { return a * (1 + a * a * (l->k1 + a * a * l->k2)); }
static double bend_slope(const wg_lens *l, double a) { return 1 + a * a * (3 * l->k1 + a * a * 5 * l->k2); }

/* How far from the axis a point is, radians. side: how far beside it */
static double aside(const double p[3], double side) { return atan2(side, p[2]); }

int wg_lens_within(double angle, const double p[3]) { return aside(p, hypot(p[0], p[1])) <= angle; }

void wg_lens_pixel(const wg_lens *l, const double p[3], double pixel[2]) {
    double side = hypot(p[0], p[1]), far = side > 0 ? wg_lens_bend(l, aside(p, side)) / side : 0;
    pixel[0] = l->cx + l->fx * p[0] * far;
    pixel[1] = l->cy + l->fy * p[1] * far;
}

double wg_lens_focal(const wg_lens *l) { return (l->fx + l->fy) / 2; }

double wg_lens_widest(const wg_lens *l) {
    double a = 0;
    while (a < ANGLE_MAX && bend_slope(l, a + 0.02) > SLOPE_MIN) a += 0.02;
    return a;
}

int wg_lens_ray(const wg_lens *l, const double pixel[2], double ray[3]) {
    double x = (pixel[0] - l->cx) / l->fx, y = (pixel[1] - l->cy) / l->fy, r = hypot(x, y), a = r;
    for (int i = 0; i < 20; i++) {
        double slope = bend_slope(l, a), step = (wg_lens_bend(l, a) - r) / slope;
        if (!(slope > SLOPE_MIN)) return -1;
        a -= step;
        if (fabs(step) < 1e-10) break;
    }
    if (!(a >= 0 && a < ANGLE_MAX) || fabs(wg_lens_bend(l, a) - r) > 1e-6) return -1;
    double k = r > 0 ? sin(a) / r : 0;
    ray[0] = x * k;
    ray[1] = y * k;
    ray[2] = cos(a);
    return 0;
}

int wg_lens_scale(const wg_lens *l, double w, double h, double to_w, double to_h, wg_lens *out) {
    double by = to_h / h;
    if (fabs(to_w - w * by) > 0.01 * to_w) return -1;
    *out = (wg_lens){ l->fx * by, l->fy * by, l->cx * by, l->cy * by, l->k1, l->k2 };
    return 0;
}

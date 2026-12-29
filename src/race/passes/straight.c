// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/passes/straight.h"

#include <math.h>

#define READINGS_MIN 5
#define ROUNDS 12
#define GOOD 10.0               /* mm: nearer to the line than this, a reading counts in full */

/* By weight. 0, or -1 */
static int weigh(const double *ms, const double *v, const double *weight, int n, wg_straight *out) {
    double w = 0, t = 0, y = 0, tt = 0, ty = 0;
    for (int i = 0; i < n; i++) {
        w += weight[i];
        t += weight[i] * ms[i];
        y += weight[i] * v[i];
        tt += weight[i] * ms[i] * ms[i];
        ty += weight[i] * ms[i] * v[i];
    }
    const double apart = w * tt - t * t;
    if (!(apart > 1e-9 * w * w)) return -1;
    out->speed = (w * ty - t * y) / apart;
    out->at = (y - out->speed * t) / w;
    return 0;
}

int wg_straight_fit(const double *ms, const double *v, int n, wg_straight *out) {
    double weight[WG_TRAIL];
    if (n < READINGS_MIN) return -1;
    for (int i = 0; i < n; i++) weight[i] = 1;
    for (int k = 0; k < ROUNDS; k++) {
        if (weigh(ms, v, weight, n, out) < 0) return -1;
        for (int i = 0; i < n; i++) weight[i] = 1 / fmax(fabs(v[i] - out->at - out->speed * ms[i]), GOOD);
    }
    return 0;
}

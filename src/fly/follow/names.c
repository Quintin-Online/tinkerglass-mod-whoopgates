// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/names.h"

#include <math.h>
#include <string.h>

#include "see/markers/pose.h"

/* The same turn, the other way round: axis times angle has more than one name for it. */
static void other_name(const double turn[3], double angle, double out[3]) {
    for (int i = 0; i < 3; i++) out[i] = turn[i] * (angle - 2 * M_PI) / angle;
}

void wg_turn_nearest(double turn[3], const double to[3]) {
    const double angle = wg_turn_size(turn);
    if (angle < 1e-6) return;
    double other[3], a = 0, b = 0;
    other_name(turn, angle, other);
    for (int i = 0; i < 3; i++) {
        a += (turn[i] - to[i]) * (turn[i] - to[i]);
        b += (other[i] - to[i]) * (other[i] - to[i]);
    }
    if (b < a) memcpy(turn, other, sizeof other);
}

void wg_turn_unwind(double turn[3]) {
    const double angle = wg_turn_size(turn);
    if (angle > M_PI) other_name(turn, angle, turn);
}

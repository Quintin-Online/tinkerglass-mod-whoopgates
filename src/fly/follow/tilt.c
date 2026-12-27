// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/tilt.h"

/* Of two answers the one nearer to what was expected is taken, unless the other fits so many times better. A flat square from afar fits two tilts about
 * equally: in a recording of the goggles with an analog drone (2026-12-09) the tilt was over 20 degrees off in 7 % of the pictures, with 1.6 here in 18 %; flown three times as fast 9 % and 16 %. */
#define ALIKE 10
/* Nor when the other fits so many pixels better: before a gate the right tilt is a pixel or two off, and ten times that is a wrong one kept until the gate
 * swings round in front of the drone. In ten flights through a gate the tilt was over 20 degrees off in 2 pictures near it, without this in 42. */
#define CLEARLY 1.0

/* How far apart two tilts are, for comparing. */
static double apart(const wg_pose *a, const wg_pose *b) {
    double from[3], to[3], s = 0;
    wg_turn(a->turn, (double[3]){ 0, 0, 1 }, from);
    wg_turn(b->turn, (double[3]){ 0, 0, 1 }, to);
    for (int i = 0; i < 3; i++) s += (from[i] - to[i]) * (from[i] - to[i]);
    return s;
}

/* The second answer fits not many times worse than the first, */
static int fits_alike(const double error[2]) { return error[1] < error[0] * ALIKE; }

/* nor many pixels worse, */
static int no_worse(const double error[2]) { return error[1] - error[0] < CLEARLY; }

/* and is more like what was expected. */
static int is_nearer(const wg_pose found[2], const wg_pose *want) { return apart(&found[1], want) < apart(&found[0], want); }

int wg_tilt_choose(const wg_pose found[2], const double error[2], const wg_pose *want) { return fits_alike(error) && no_worse(error) && is_nearer(found, want); }

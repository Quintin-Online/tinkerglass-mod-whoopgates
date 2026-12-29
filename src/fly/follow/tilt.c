// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/tilt.h"

#include <math.h>

/* A flat square from afar fits two tilts about equally, and one smeared reading can fit the wrong one a pixel better. In four recordings of the goggles
 * (2026-12-26), 12,030 pictures, the marker was the wrong way round in 13.1 % when one reading could decide, and with these in 4.8 %. */
#define ENOUGH 3.0              /* so much doubt, and the other tilt is taken */
#define ONE_SAYS 1.5            /* no reading adds more */
#define NOISE_PX 0.3            /* how far off the corners of a good reading are: less than that tells nothing */

/* How far apart two tilts are, for comparing. */
static double apart(const wg_pose *a, const wg_pose *b) {
    double from[3], to[3], s = 0;
    wg_turn(a->turn, (double[3]){ 0, 0, 1 }, from);
    wg_turn(b->turn, (double[3]){ 0, 0, 1 }, to);
    for (int i = 0; i < 3; i++) s += (from[i] - to[i]) * (from[i] - to[i]);
    return s;
}

int wg_tilt_nearer(const wg_pose found[2], const wg_pose *want) { return apart(&found[1], want) < apart(&found[0], want); }

/* How much more likely one reading makes the other: the logarithm, for errors spread evenly round nothing by an unknown amount. */
static double says(double kept, double other) { return fmin(log((kept * kept + NOISE_PX * NOISE_PX) / (other * other + NOISE_PX * NOISE_PX)), ONE_SAYS); }

int wg_tilt_other(double *doubt, double kept, double other) {
    *doubt = fmax(*doubt + says(kept, other), 0);
    if (*doubt < ENOUGH) return 0;
    *doubt = 0;
    return 1;
}

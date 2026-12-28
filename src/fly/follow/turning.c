// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/turning.h"

#include <math.h>

/* All three are chosen on simulated flights and four recordings of the goggles (2026-12-26). */
#define STEADY 0.5              /* how much of a new turn is taken for drawing ahead: with less a gate trembles less, and is shown further from its place */
#define FAST (30 * M_PI / 180 / 1000)   /* radians a ms: a marker held while the camera turns faster is smeared, and bent by the lens: it tells no speed */
#define FADE_MS 1200.0          /* how the camera turns on is a guess */

/* What a marker looked like is seen at another place, through the lens in another shape; out of its sight it is not held. */
static void turn_held(const wg_flight *f, wg_held *h, const double turn[3]) {
    for (int i = 0; h->known && i < 4; i++) {
        double ray[3], turned[3];
        h->known = wg_lens_ray(&f->lens, h->corner[i], ray) == 0;
        wg_turn(turn, ray, turned);
        h->known &= wg_lens_within(f->widest, turned);
        wg_lens_pixel(&f->lens, turned, h->corner[i]);
    }
}

/* How far the camera turned in so many ms: as measured, or on as it did. */
static void swing(wg_swinging *s, const double *turn, double gone, double by[3]) {
    const double fades = exp(-gone / FADE_MS);
    s->fast = turn && wg_turn_size(turn) > FAST * gone;
    for (int i = 0; i < 3; i++) {
        by[i] = turn ? turn[i] : s->now[i] * gone * fades;
        s->now[i] = by[i] / gone;
        s->steady[i] += STEADY * (s->now[i] - s->steady[i]);
    }
}

double wg_flight_since(const wg_flight *f, int64_t ms) { return f->swing.ms ? fmax((double)(ms - f->swing.ms), 0) : 0; }

void wg_flight_turn(wg_flight *f, const double *turn, int64_t ms) {
    const double gone = wg_flight_since(f, ms);
    double by[3];
    f->swing.ms = ms;
    if (gone <= 0) return;
    swing(&f->swing, turn, gone, by);
    for (int k = 0; k < f->n; k++) {
        const int i = f->met[k];
        wg_track_turn(&f->track[i], by);
        wg_track_turn(&f->hint[i], by);
        turn_held(f, &f->held[i], by);
    }
}

int wg_flight_gate(const wg_flight *f, int place, int64_t ms, wg_gate *gate, wg_pose *pose) {
    const double on = wg_flight_since(f, ms), turn[3] = { f->swing.steady[0] * on, f->swing.steady[1] * on, f->swing.steady[2] * on };
    if (wg_gate_of(place + 1, gate) < 0 || wg_track_at(&f->track[place], ms, pose) < 0) return -1;
    wg_pose_turn(pose, turn);
    return 0;
}

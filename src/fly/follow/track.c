// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/track.h"

#include <math.h>
#include <string.h>

#include "fly/follow/names.h"
#include "fly/follow/tilt.h"
#include "tg_whoopgates_contract.h"

#define TRUST 0.6               /* how much of what a picture says beyond what was expected is taken */
#define TRUST_SPEED 0.3
#define AGAIN_MS 300            /* not seen for so long, it starts anew: what was expected is worth nothing */
/* When it is not seen its speed fades so: how it goes on is a guess. From a recording of the goggles with an analog drone (2026-12-09), its marker
 * hidden for 0.1 to 0.5 s on the way in: moving on for longer halves the error of the gate's size, and its place is no worse. */
#define FADE_TURN_MS 300.0
/* A flat square's tilt is read badly, so a change of it in one picture says little about how it turns: so many ms of not turning are weighed against it. In
 * six recordings (2026-12-09 and 10), the readings hidden for 0.05 to 0.4 s: a gate seen from its edge that was not in 0.9 % of those pictures, before in 5.7 % (analog),
 * and in 0.4 %, before 1.5 % (DJI O4). */
#define STILL_MS 200.0
#define FADE_MOVE_MS 1200.0
#define ONCE_MS 100             /* seen only once, how it moves is not known: it would stand still on the panel */

/* How long a speed that fades still counts in full. */
static double lasts(double ms, double fade) { return fade * (1 - exp(-ms / fade)); }

static void ahead(const wg_track *t, double ms, wg_pose *out) {
    const double turns = lasts(ms, FADE_TURN_MS), moves = lasts(ms, FADE_MOVE_MS);
    for (int i = 0; i < 3; i++) {
        out->turn[i] = t->pose.turn[i] + t->turning[i] * turns;
        out->at[i] = t->pose.at[i] + t->moving[i] * moves;
    }
}

/* What a picture says about how the marker turns: rolling round the line of sight is read well, its tilt is not. */
static void turns_so(const double turn[3], const double at[3], double gone, double out[3]) {
    const double roll = wg_dot(turn, at) / fmax(wg_dot(at, at), 1), tilt = gone / (gone + STILL_MS);
    for (int i = 0; i < 3; i++) out[i] = (roll * at[i] + tilt * (turn[i] - roll * at[i])) / gone;
}

/* once: for how long one seen only once is still there, ms */
static int within(const wg_track *t, int64_t ms, int once, wg_pose *out) {
    if (!t->known || ms - t->ms > (t->moves ? TG_FLY_HOLD_MS : once)) return -1;
    ahead(t, (double)(ms - t->ms), out);
    return 0;
}

int wg_track_at(const wg_track *t, int64_t ms, wg_pose *out) { return within(t, ms, ONCE_MS, out); }
int wg_track_near(const wg_track *t, int64_t ms, wg_pose *out) { return within(t, ms, AGAIN_MS, out); }

void wg_track_see(wg_track *t, const wg_pose found[2], const double error[2], int64_t ms, int tells_speed) {
    wg_pose want;
    if (ms - t->ms > AGAIN_MS || wg_track_near(t, ms, &want) < 0) {
        *t = (wg_track){ .known = 1, .ms = ms, .pose = found[0] };
        return;
    }
    double gone = (double)(ms - t->ms);
    if (gone <= 0) return;
    /* the second picture is the first to tell a movement: nothing is known yet to weigh it against */
    const double trust = t->moves ? TRUST : 1, trust_speed = tells_speed * (t->moves ? TRUST_SPEED : 1);
    const int nearer = wg_tilt_nearer(found, &want), over = wg_tilt_other(&t->doubt, error[nearer], error[!nearer]);
    wg_pose got = found[over ? !nearer : nearer];
    if (over) memcpy(want.turn, got.turn, sizeof want.turn);            /* it did not turn: it was expected the wrong way round */
    wg_turn_nearest(got.turn, want.turn);
    double turn[3], turning[3];
    for (int i = 0; i < 3; i++) turn[i] = got.turn[i] - want.turn[i];
    turns_so(turn, got.at, gone, turning);
    for (int i = 0; i < 3; i++) {
        double at = got.at[i] - want.at[i];
        t->pose.turn[i] = want.turn[i] + trust * turn[i];
        t->pose.at[i] = want.at[i] + trust * at;
        t->turning[i] += trust_speed * turning[i];
        t->moving[i] += trust_speed * at / gone;
    }
    wg_turn_unwind(t->pose.turn);
    t->ms = ms;
    t->moves |= tells_speed;
}

void wg_track_turn(wg_track *t, const double turn[3]) {
    double moving[3];
    wg_pose_turn(&t->pose, turn);
    wg_turn(turn, t->moving, moving);
    memcpy(t->moving, moving, sizeof moving);
}

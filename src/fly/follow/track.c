// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/follow/track.h"

#include <math.h>
#include <string.h>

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
/* Of two answers the one nearer to what was expected is taken, unless the other fits so many times better. A flat square from afar fits two tilts about
 * equally: in the same recording the tilt was over 20 degrees off in 7 % of the pictures, with 1.6 here in 18 %; flown three times as fast 9 % and 16 %. */
#define ALIKE 10
/* Nor when the other fits so many pixels better: before a gate the right tilt is a pixel or two off, and ten times that is a wrong one kept until the gate
 * swings round in front of the drone. In ten flights through a gate the tilt was over 20 degrees off in 2 pictures near it, without this in 42. */
#define CLEARLY 1.0

static double angle_of(const double turn[3]) { return sqrt(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2]); }

/* The same turn, the other way round: axis times angle has more than one name for it. */
static void other_name(const double turn[3], double angle, double out[3]) {
    for (int i = 0; i < 3; i++) out[i] = turn[i] * (angle - 2 * M_PI) / angle;
}

/* turns, small or large, by the name nearest to another */
static void nearest(double turn[3], const double to[3]) {
    const double angle = angle_of(turn);
    if (angle < 1e-6) return;
    double other[3], a = 0, b = 0;
    other_name(turn, angle, other);
    for (int i = 0; i < 3; i++) {
        a += (turn[i] - to[i]) * (turn[i] - to[i]);
        b += (other[i] - to[i]) * (other[i] - to[i]);
    }
    if (b < a) memcpy(turn, other, sizeof other);
}

static double apart(const wg_pose *a, const wg_pose *b) {
    double from[3], to[3], s = 0;
    wg_turn(a->turn, (double[3]){ 0, 0, 1 }, from);
    wg_turn(b->turn, (double[3]){ 0, 0, 1 }, to);
    for (int i = 0; i < 3; i++) s += (from[i] - to[i]) * (from[i] - to[i]);
    return s;
}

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

/* up to half a turn, so that a drone rolling on and on does not wind it up */
static void unwind(double turn[3]) {
    const double angle = angle_of(turn);
    if (angle > M_PI) other_name(turn, angle, turn);
}

void wg_track_see(wg_track *t, const wg_pose found[2], const double error[2], int64_t ms) {
    wg_pose want;
    if (ms - t->ms > AGAIN_MS || wg_track_near(t, ms, &want) < 0) {
        *t = (wg_track){ .known = 1, .ms = ms, .pose = found[0] };
        return;
    }
    double gone = (double)(ms - t->ms);
    if (gone <= 0) return;
    /* the second picture is the first to tell a movement: nothing is known yet to weigh it against */
    double trust = t->moves ? TRUST : 1, trust_speed = t->moves ? TRUST_SPEED : 1;
    int second = error[1] < error[0] * ALIKE && error[1] - error[0] < CLEARLY && apart(&found[1], &want) < apart(&found[0], &want);
    wg_pose got = found[second];
    nearest(got.turn, want.turn);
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
    unwind(t->pose.turn);
    t->ms = ms;
    t->moves = 1;
}

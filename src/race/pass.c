// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/pass.h"

#include <math.h>

#include "draw/shape.h"
#include "race/path.h"

#define GONE_MS 350             /* out of view for so long: it was not only blurred */
#define NEAR_MM 1600            /* from the marker, when it was seen last: further away it was not the gate that took it out of view */
/* From the opening's edge to where the path meets the gate: for the first the path is not known better, the second is clearly past (path.c) */
#define BESIDE_MM 390
#define PAST_MM 690

const char *const wg_pass_said[] = { [WG_THROUGH] = "flown through", [WG_PAST] = "flown past", [WG_UNSURE] = "not known" };

void wg_pass_begin(wg_passes *p) { p->n = 0; }

void wg_pass_see(wg_passes *p, const wg_flight *f, int64_t ms) {
    while (p->n < f->n) p->trail[p->n++].n = 0;
    for (int k = 0; k < p->n; k++) {
        const wg_track *t = &f->track[f->met[k]];
        wg_sight s = { .ms = ms };
        if (!t->known || t->ms != ms) continue;
        wg_pose_camera(&t->pose, s.at);
        wg_trail_add(&p->trail[k], &s);
    }
}

static int verdict(int number, const wg_trail *t) {
    wg_gate gate;
    double middle[2], half, at[2];
    if (wg_gate_of(number, &gate) < 0 || wg_path_end(t, at) < 0) return WG_UNSURE;
    wg_shape_opening(&gate, middle, &half);
    const double off = hypot(at[0] - middle[0], at[1] - middle[1]) - half;
    if (off <= BESIDE_MM) return WG_THROUGH;
    return off > PAST_MM ? WG_PAST : WG_UNSURE;
}

int wg_pass_next(wg_passes *p, const wg_flight *f, int64_t ms, wg_pass *out) {
    for (int k = 0; k < p->n; k++) {
        const wg_sight *last = wg_trail_back(&p->trail[k], 0);
        if (!last || ms - last->ms <= GONE_MS || !(sqrt(wg_dot(last->at, last->at)) <= NEAR_MM)) continue;
        const int number = f->met[k] + 1;
        *out = (wg_pass){ number, verdict(number, &p->trail[k]) };
        p->trail[k].n = 0;
        return 1;
    }
    return 0;
}

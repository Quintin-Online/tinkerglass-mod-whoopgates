// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/swing/swing.h"

#include <string.h>

#include "see/markers/pose.h"
#include "see/swing/align.h"

#define SURE 0.002              /* radians: a turn less sure than that is not known: there is too little in the picture */
#define OFF_MOST 0.3            /* nor one that leaves such a share of the picture off: it is torn, or another one */
#define HARDLY 0.003            /* radians: after so small a turn there is no second guess */

void wg_swing_begin(wg_swing *s, const wg_lens *lens, int w, int h) {
    int rows;
    const int step = wg_small_step(w, h, &rows);
    memset(s, 0, sizeof *s);
    for (int n = 0; step && n < WG_LEVELS; n++) {
        const int by = n == WG_FINE ? WG_CELL : WG_CELL * WG_CELL;
        wg_cells_begin(&s->cells[n], lens, WG_SMALL_W / by, rows / by, by * step);
    }
    wg_still_begin(&s->still, s->cells[WG_FINE].w, s->cells[WG_FINE].h);
    for (int i = 0; i < WG_CELLS; i++) s->all[i] = 1;
}

static void take(wg_swing *s, const uint8_t *small) {
    const wg_cells *fine = &s->cells[WG_FINE];
    float all[WG_SMALL_W * WG_SMALL_H] = { 0 };
    s->now = !s->now;
    float *px = s->px[WG_FINE][s->now];
    for (int i = 0; i < WG_CELL * fine->h * WG_SMALL_W; i++) all[i] = small[i];
    wg_cells_coarser(all, WG_SMALL_W, px, fine->w, fine->h);
    for (int i = 0; i < fine->w * fine->h; i++) px[i] -= s->still.still[i];
    wg_cells_coarser(px, fine->w, s->px[WG_COARSE][s->now], s->cells[WG_COARSE].w, s->cells[WG_COARSE].h);
}

static int align(const wg_swing *s, int level, double turn[3], wg_match *is) {
    const wg_pair p = { &s->cells[level], s->px[level][!s->now], s->px[level][s->now], level == WG_FINE ? s->still.counts : s->all };
    return wg_align(&p, turn, is);
}

/* From no turn and from one as fast as the last: what looks more alike in the coarse cells. 0, or -1: neither. */
static int start(const wg_swing *s, double ms, double turn[3]) {
    double best = 2;            /* more than all of it off */
    for (int from = 0; from < 2; from++) {
        double guess[3] = { 0 };
        wg_match is;
        for (int k = 0; from && k < 3; k++) guess[k] = s->last[k] * ms;
        if (from && wg_turn_size(guess) < HARDLY) break;
        if (align(s, WG_COARSE, guess, &is) < 0 || is.off >= best) continue;
        best = is.off;
        memcpy(turn, guess, sizeof guess);
    }
    return best < 2 ? 0 : -1;
}

static int is_known(const wg_match *is) { return is->off < OFF_MOST && is->sure < SURE; }

int wg_swing_see(wg_swing *s, const uint8_t small[WG_SMALL_W * WG_SMALL_H], double ms, double turn[3]) {
    double found[3];
    wg_match is;
    take(s, small);
    const int known = s->seen && start(s, ms, found) == 0 && align(s, WG_FINE, found, &is) == 0 && is_known(&is);
    s->seen = 1;
    memset(s->last, 0, sizeof s->last);
    if (!known) return -1;
    for (int k = 0; k < 3; k++) {
        turn[k] = found[k];
        s->last[k] = found[k] / ms;
    }
    wg_still_learn(&s->still, s->px[WG_FINE][s->now], wg_turn_size(turn) * s->cells[WG_FINE].x[1]);
    return 0;
}

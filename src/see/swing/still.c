// SPDX-License-Identifier: AGPL-3.0-or-later
#include "see/swing/still.h"

#include <math.h>
#include <string.h>

#define TEXT 12.0               /* grey levels: what stands still with so much contrast counts half */
#define NEAR 3                  /* cells to each side: what is finer in the mean than these round it stands still */
#define MEAN_WAY 150.0          /* cells: over such a way the mean is taken */
#define MEAN_FROM 30.0          /* cells: before, the mean tells nothing, and in full from twice that */
#define LEAST 0.05              /* cells: a picture that hardly moved does not tell what stands still, */
#define MOST 1.5                /* nor one that moved far more than one that moved a cell */

/* The mean over up to NEAR cells to each side, step apart, in lines of n, line apart. */
static void blur(const float *from, float *to, int lines, int line, int n, int step) {
    for (int l = 0; l < lines; l++) for (int i = 0; i < n; i++) {
        float sum = 0;
        const int a = i > NEAR ? i - NEAR : 0, b = i + NEAR < n ? i + NEAR : n - 1;
        for (int k = a; k <= b; k++) sum += from[l * line + k * step];
        to[l * line + i * step] = sum / (float)(b - a + 1);
    }
}

/* In the mean everything that moves is blurred: what is not stands still. */
static void sort_out(wg_still *s) {
    const float share = (float)fmin(fmax(s->way / MEAN_FROM - 1, 0), 1);
    float across[WG_CELLS] = { 0 }, round[WG_CELLS] = { 0 };
    blur(s->mean, across, s->h, s->w, s->w, 1);
    blur(across, round, s->w, 1, s->h, s->w);
    for (int i = 0; i < s->w * s->h; i++) {
        s->still[i] = share * (s->mean[i] - round[i]);
        s->counts[i] = 1 / (1 + s->still[i] * s->still[i] / (float)(TEXT * TEXT));
    }
}

void wg_still_begin(wg_still *s, int w, int h) {
    memset(s, 0, sizeof *s);
    s->w = w;
    s->h = h;
    sort_out(s);
}

void wg_still_learn(wg_still *s, const float *px, double moved) {
    if (moved < LEAST) return;
    s->way += fmin(moved, MOST);
    const float part = (float)(fmin(moved, MOST) / fmin(s->way, MEAN_WAY));
    for (int i = 0; i < s->w * s->h; i++) s->mean[i] += part * (px[i] + s->still[i] - s->mean[i]);
    sort_out(s);
}

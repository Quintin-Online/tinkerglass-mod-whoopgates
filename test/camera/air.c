// SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include "air.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "fm_cvbs_demod.h"
#include "iq_pack.h"
#include "iqlp.h"
#include "noise.h"

/* The signal as the Analog FPV mod's test/chain_test.c makes it: rate, timing, levels and deviation. */
#define FS 15360000.0
#define BLOCK 2048
#define FSC (1e6 * 315.0 / 88.0)
#define LINE (227.5 / FSC)
#define FIELD (262.5 * LINE)
#define AMPLITUDE 90.0
#define SETTLE 6                /* fields until the decoder is locked */

/* IRE at time t: black at 7.5, white at 100, a burst and no colour */
static double composite(const picture *im, double t) {
    double tf = fmod(t, FIELD), us = fmod(t, LINE) * 1e6;
    int line = (int)(tf / LINE) - 20;
    if (tf < 3 * LINE) return fmod(tf, LINE / 2) < 27.1e-6 ? -40 : 0;
    if (us < 4.7) return -40;
    if (us > 5.6 && us < 7.8) return -20 * cos(2 * M_PI * FSC * t);
    if (line < 0 || line >= im->h || us < 10.5 || us > 62) return 0;
    double x = (us - 10.5) / 51.5 * (im->w - 1);
    int i = (int)x, j = i + 1 < im->w ? i + 1 : i;
    const uint8_t *row = im->px + line * im->w;
    return 7.5 + 92.5 / 255 * (row[i] + (x - i) * (row[j] - row[i]));
}

void air_fields(const picture *camera, double cnr, picture *fields, int n) {
    static fm_cvbs_demod_t d;
    static iqlp_t filter;
    static uint8_t lut[IQP_LUT_SIZE], phases[IQLP_MAX];
    int8_t iq[2 * BLOCK];
    unsigned seed = 1;
    double phase = 0, sigma = AMPLITUDE / sqrt(2 * pow(10, cnr / 10));
    iqp_build_phase_lut(lut);
    iqlp_reset(&filter);
    fm_cvbs_init(&d, (uint32_t)FS, 1);
    d.despike = CVBS_CLICK_IMPULSES;
    d.steady_black = 1;
    d.flywheel = 1;
    long at = 0;
    for (int seen = 0; seen < SETTLE + n;) {
        for (int i = 0; i < BLOCK; i++, at++) {
            phase += -0.3 + 0.858 / 40 * composite(camera, at / FS);
            double v[2] = { AMPLITUDE * cos(phase) + sigma * gauss(&seed), AMPLITUDE * sin(phase) + sigma * gauss(&seed) };
            for (int k = 0; k < 2; k++) iq[2 * i + k] = (int8_t)(v[k] > 127 ? 127 : v[k] < -128 ? -128 : lrint(v[k]));
        }
        iqlp_load8(&filter, iq, BLOCK, 0);
        iqlp_phase(&filter, BLOCK, lut, phases);
        if (fm_cvbs_process_phase8(&d, phases, BLOCK) <= 0) {
            if (at > (SETTLE + n + 4) * FIELD * FS) abort();        /* the decoder found no fields */
            continue;
        }
        if (seen >= SETTLE) {
            picture f = fields[seen - SETTLE] = picture_of(CVBS_OUT_W, AIR_LINES);
            for (int y = 0; y < AIR_LINES; y++) memcpy(f.px + y * f.w, d.out_y[y], CVBS_OUT_W);
        }
        seen++;
    }
}

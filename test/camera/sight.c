/*
 * sight.c — from where to where a simulated camera's picture gives a gate's marker:
 *   sight <marker> digital <fov> <noise> <aside> <turned> <from mm> <to mm>
 *   sight <marker> analog <fov> <cnr dB> <aside> <turned> <from mm> <to mm>
 * A distance counts when three pictures in a row give that marker once and nothing else. The answer: the
 * first distance that counts, the last one before one that does not, and how many other markers were seen.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "air.h"
#include "see/markers/find.h"
#include "tg_whoopgates_contract.h"
#include "view.h"

#pragma weak air_fields          /* without the Analog FPV mod's decoder there is no air.c */
#define PICTURES 3
#define STEP 250
#define MOST 8

int main(int argc, char **argv) {
    if (argc < 9) return 2;
    int marker = atoi(argv[1]), analog = !strcmp(argv[2], "analog");
    if (analog && !air_fields) return 2;
    double fov = atof(argv[3]), quality = atof(argv[4]), aside = atof(argv[5]), turned = atof(argv[6]);
    /* analog: twice the 640 pixels a decoded line has, so that the signal and not this picture sets the detail */
    view_camera cam = analog ? (view_camera){ 1280, AIR_LINES, fov, 0, 0, 0 } : (view_camera){ 1440, 1080, fov, 0.7, 0.7, quality };
    wg_finder *finder = wg_finder_open(1);
    if (!finder) return 1;
    int first = 0, last = 0, lost = 0, others = 0;
    for (int mm = atoi(argv[7]); mm <= atoi(argv[8]) && lost < 4; mm += STEP) {
        picture im[PICTURES];
        if (analog) {
            picture seen = view_sheet(&cam, marker, TG_GATE_MARKER_MM, mm, aside, turned, 1);
            air_fields(&seen, quality, im, PICTURES);
            free(seen.px);
        } else for (int i = 0; i < PICTURES; i++) im[i] = view_sheet(&cam, marker, TG_GATE_MARKER_MM, mm, aside, turned, (unsigned)i + 1);
        int good = 0;
        for (int i = 0; i < PICTURES; i++) {
            wg_mark found[MOST];
            const int n = wg_find(finder, im[i].px, im[i].w, im[i].h, im[i].w, found, MOST);
            int right = 0;
            for (int k = 0; k < n; k++) right += found[k].number == marker;
            const int wrong = n - right;
            good += right == 1 && !wrong;
            others += wrong;
            free(im[i].px);
        }
        if (good == PICTURES && !lost) {
            if (!first) first = mm;
            last = mm;
        } else if (first) lost++;
    }
    printf("%d %d %d\n", first, last, others);
    wg_finder_close(finder);
    return 0;
}

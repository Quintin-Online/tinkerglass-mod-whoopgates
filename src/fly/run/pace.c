// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/pace.h"

#define NAP_MS 3                /* between two looks for a new picture, once it is due */
#define EARLY_MS 4              /* it is looked for so long before */
#define LONGEST_MS 50           /* pictures come at least this often */
#define FIXED_MS 100            /* a buffer on the panel for so long is written again and again */
#define FIELD_MS 17             /* then it is taken so often: NTSC's 59.94 fields a second (PAL has 50) */

int wg_pace_wait(wg_pace *p, uint64_t address, int64_t now) {
    if (address != p->address) {
        p->every = now - p->last < LONGEST_MS ? now - p->last : 0;
        p->address = address;
        p->moved = now;
    } else if (now - p->moved < FIXED_MS) {
        int64_t due = p->last + p->every - EARLY_MS - now;
        return due > NAP_MS ? (int)due : NAP_MS;
    } else if (now - p->last < FIELD_MS) return (int)(p->last + FIELD_MS - now);
    p->last = now;
    return 0;
}
int wg_pace_look(wg_pace *p, int64_t now) {
    if (now - p->moved >= FIXED_MS && now - p->looked < FIXED_MS) return 0;
    p->looked = now;
    return 1;
}

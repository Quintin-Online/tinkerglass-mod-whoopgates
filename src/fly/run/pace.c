// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/pace.h"

#define NAP_MS 3                /* between two looks for a new picture, once it is due */
#define EARLY_MS 4              /* it is looked for so long before */
#define LONGEST_MS 50           /* pictures come at least this often */
#define FIXED_MS 100            /* a buffer on the panel for so long is written again and again: then it is taken every FIELD_MS */
#define FIELD_MS 16             /* no less often than fields come, NTSC's every 16.7 ms (PAL's every 20): with 17 one in 50 is missed */

/* Another buffer is on the panel: a new picture. The next one is due as long after it as it came after the last. */
static void turned(wg_pace *p, uint64_t address, int64_t now) {
    const int64_t since = now - p->last;
    p->every = since < LONGEST_MS ? since : 0;
    p->address = address;
    p->moved = now;
}

/* Whether the buffer has stayed so long that every picture is written into it. */
static int stays(const wg_pace *p, int64_t now) { return now - p->moved >= FIXED_MS; }

/* how long until the next buffer is to be looked for, ms: never 0 */
static int until_buffer(const wg_pace *p, int64_t now) {
    const int64_t due = p->last + p->every - EARLY_MS - now;
    return due > NAP_MS ? (int)due : NAP_MS;
}

/* how long until the next field can be in a buffer that stays, ms; 0: it can */
static int until_field(const wg_pace *p, int64_t now) {
    const int64_t due = p->last + FIELD_MS - now;
    return due > 0 ? (int)due : 0;
}

int wg_pace_wait(wg_pace *p, uint64_t address, int64_t now) {
    int wait = 0;
    if (address != p->address) turned(p, address, now);
    else wait = stays(p, now) ? until_field(p, now) : until_buffer(p, now);
    if (!wait) p->last = now;
    return wait;
}

int wg_pace_look(wg_pace *p, int64_t now) {
    if (stays(p, now) && now - p->looked < FIXED_MS) return 0;
    p->looked = now;
    return 1;
}

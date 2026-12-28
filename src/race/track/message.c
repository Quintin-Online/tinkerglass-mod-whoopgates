// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/track/message.h"

void wg_message_tell(wg_message *m, int what) { *m = (wg_message){ .what = what }; }

void wg_message_wait(wg_message *m, int seen, int64_t ms) {
    if (!m->what) return;
    if (m->since && !wg_told_yet(m->since, ms, WG_NEWS_MS)) *m = (wg_message){ 0 };
    else if (!m->since && seen) m->since = ms;
}

int wg_message_words(const wg_message *m, int gates, wg_told *out) {
    *out = (wg_told){ 0 };
    if (!m->since) return 0;
    if (m->what == WG_LEARNING) wg_tell(out, "LEARNING TRACK", WG_PLAIN);
    else wg_tell_gates(out, "TRACK READY", gates, WG_GOOD);
    return 1;
}

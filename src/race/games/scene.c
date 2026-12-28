// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/scene.h"

#include <math.h>
#include <string.h>

#include "race/games/game.h"

static const char *const titles[WG_GAMES] = { [WG_TIME_ATTACK] = "TIME ATTACK", [WG_CHASE] = "CHASE" };

void wg_scene_make(const wg_play *p, int kind, int record, int64_t ms, wg_board *out) {
    const double left = wg_timed_left(&p->timed, ms);
    const int next = wg_play_next(p, ms);
    memset(out, 0, sizeof *out);
    wg_tell(&out->item[WG_LAP], left > 0 ? titles[kind] : "TIME UP", WG_PLAIN);
    wg_tell_seconds(&out->item[WG_TIME], "TIME", ceil(left / 10));
    if (next >= 0) {
        wg_tell_count(&out->item[WG_NEXT], "FLY", next + 1, WG_PLAIN);
        wg_tell_count(&out->then, "THEN", p->chase.then + 1, WG_PLAIN);
    }
    wg_tell_count(&out->item[WG_LAST], "GATES", p->gates, p->beaten ? WG_GOOD : WG_PLAIN);
    if (record) wg_tell_count(&out->item[WG_BEST], "RECORD", record, WG_PLAIN);
    if (p->beaten && wg_told_yet(p->beaten_ms, ms, WG_NEWS_MS)) wg_tell(&out->news, "NEW RECORD", WG_GOOD);
}

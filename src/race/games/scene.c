// SPDX-License-Identifier: AGPL-3.0-or-later
#include "race/games/scene.h"

#include <math.h>
#include <string.h>

#include "race/games/game.h"

#define LOW_MS 10000            /* with so much time left it is running out */
#define LAST_MS 5000            /* and with so much it is nearly up */

static const char *const titles[WG_GAMES] = { [WG_TIME_ATTACK] = "TIME ATTACK", [WG_CHASE] = "CHASE" };

/* The last games: the best of them is good, unless the one that has just ended is better. */
static void tell_games(const wg_play *p, int ended, wg_board *b) {
    const int last = p->results.flown, first = wg_results_first(last, WG_RACED);
    int best = ended && p->gates > 1 ? p->gates : 1;
    for (int game = first; game <= last; game++) best = (int)fmax(best, wg_results_of(&p->results, game)->gates);
    for (int game = first; game <= last; game++) {
        wg_raced *to = &b->raced[game - first];
        const int gates = wg_results_of(&p->results, game)->gates;
        wg_tell_count(&to->race, "GAME", game, WG_PLAIN);
        wg_tell_count(&to->total, "GATES", gates, gates == best ? WG_GOOD : WG_PLAIN);
        to->rows = 1;
    }
}

static int time_tone(double left) {
    if (left <= LAST_MS) return WG_BAD;
    return left <= LOW_MS ? WG_LOW : WG_PLAIN;
}

void wg_scene_make(const wg_play *p, int kind, int record, int64_t ms, wg_board *out) {
    const double left = wg_timed_left(&p->timed, ms);
    const int next = wg_play_next(p, ms);
    memset(out, 0, sizeof *out);
    wg_tell(&out->item[WG_LAP], left > 0 ? titles[kind] : "TIME UP", WG_PLAIN);
    wg_tell_seconds(&out->item[WG_TIME], "TIME", ceil(left / 10), time_tone(left));
    if (next >= 0) {
        wg_tell_count(&out->item[WG_NEXT], "FLY", next + 1, WG_PLAIN);
        wg_tell_count(&out->then, "THEN", p->chase.then + 1, WG_PLAIN);
    }
    wg_tell_count(&out->item[WG_LAST], "GATES", p->gates, p->beaten ? WG_GOOD : WG_PLAIN);
    if (record) wg_tell_count(&out->item[WG_BEST], "RECORD", record, WG_PLAIN);
    tell_games(p, left <= 0, out);
    if (p->beaten && wg_told_yet(p->beaten_ms, ms, WG_NEWS_MS)) wg_tell(&out->news, "NEW RECORD", WG_GOOD);
}

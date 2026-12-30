// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fly/run/racing.h"

#include <stddef.h>

#include "log/log.h"
#include "log/long_line.h"
#include "race/games/scene.h"
#include "race/passes/path.h"

#define ALL_OPEN_MS 1000        /* so long after its last sight every pass is told (race/passes/pass.c) */

int wg_racing_open(wg_racing *r, const char *folder, int debug) {
    r->debug = debug;
    r->desk = wg_desk_open(folder, &r->race.route, &r->records);
    return r->desk ? 0 : -1;
}

void wg_racing_begin(wg_racing *r) { wg_pass_begin(&r->passes); }

/* The game against the clock goes on. ready: it can be played */
static void play_on(wg_racing *r, int ready, int64_t ms) {
    const int kind = r->now.game.kind;
    if (wg_play_wait(&r->play, ready, kind == WG_CHASE ? r->race.route.n : 0, r->now.game.ms, ms, &r->records.gates[kind])) wg_desk_records(r->desk, &r->records);
}

static void end_game(wg_racing *r, int64_t ms) {
    if (wg_play_end(&r->play, ms, &r->records.gates[r->now.game.kind])) wg_desk_records(r->desk, &r->records);
}

/* A game against the clock is chosen, and there is a track for it. */
static int in_game(const wg_racing *r) { return wg_game_timed(&r->now.game) && !r->race.learning && r->race.route.n; }

static int is_to_learn(const wg_racing *r) { return r->now.learn || (r->now.game.kind && !r->race.route.n); }

static void begin_learning(wg_racing *r) {
    wg_race_learn(&r->race);
    wg_message_tell(&r->message, WG_LEARNING);
}

static void end_learning(wg_racing *r) {
    wg_race_give_up(&r->race);
    wg_message_tell(&r->message, WG_NO_MESSAGE);
}

static void obey_switches(wg_racing *r, int64_t ms) {
    wg_switches next = r->now;
    wg_desk_switches(r->desk, &next);
    const int asked = next.learn && !r->now.learn;
    if (next.game.kind != r->now.game.kind || next.game.ms != r->now.game.ms) end_game(r, ms);
    r->now = next;
    wg_race_of(&r->race, r->now.game.laps);
    const int learn = is_to_learn(r);
    if (asked || (learn && !r->race.learning)) begin_learning(r);
    if (!learn && r->race.learning) end_learning(r);
}

#define IN_A_LINE 10            /* sights, so that none is cut off (TG_LIMIT_LOG_LINE) */

/* Where the drone was in the sights a pass is told from, the last one first. */
static void tell_sights(int number, const wg_trail *from_these) {
    const wg_sight *seen[WG_TRAIL];
    const int n = wg_path_sights(from_these, seen);
    for (int from = 0; from < n; from += IN_A_LINE) {
        wg_long_line l = { 0 };
        wg_long_line_add(&l, "AprilTag %d was seen, ms before and mm: ", number);
        for (int i = from; i < n && i < from + IN_A_LINE; i++)
            wg_long_line_add(&l, "%s%d %.0f %.0f %.0f", i > from ? ", " : "", (int)(seen[0]->ms - seen[i]->ms), seen[i]->at[0], seen[i]->at[1], seen[i]->at[2]);
        wg_log_info("%s", l.text);
    }
}

/* The passes known at a time; ms: now */
static void take_passes(wg_racing *r, const wg_flight *f, int64_t known, int64_t ms) {
    wg_pass p;
    while (wg_pass_next(&r->passes, f, known, &p)) {
        wg_log_info("AprilTag %d out of view near its gate: %s", p.number, wg_pass_said[p.verdict]);
        if (r->debug && p.verdict != WG_THROUGH) tell_sights(p.number, &r->passes.told);
        wg_play_pass(&r->play, &r->race.route, &p);
        if (!wg_race_pass(&r->race, &p, ms)) continue;
        r->now.learn = 0;
        r->records = (wg_records){ 0 };         /* they were flown on another track, as was the game that may still be shown */
        r->play = (wg_play){ 0 };
        wg_message_tell(&r->message, WG_READY);
        wg_desk_records(r->desk, &r->records);
        wg_desk_learned(r->desk, &r->race.route);
        wg_log_info("the track is learned: %d gates", r->race.route.n);
    }
}

void wg_racing_see(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r, ms);
    wg_race_wait(&r->race, ms);
    wg_pass_see(&r->passes, f, ms);
    take_passes(r, f, ms, ms);
    wg_message_wait(&r->message, !r->now.menu, ms);
    play_on(r, in_game(r) && !r->now.menu && !r->message.what, ms);
}

void wg_racing_lost(wg_racing *r, const wg_flight *f, int64_t ms) {
    obey_switches(r, ms);
    take_passes(r, f, ms + ALL_OPEN_MS, ms);
    play_on(r, in_game(r) && !r->now.menu && r->play.timed.go && !r->play.done, ms);            /* but none begins */
    if (!r->race.learning) return;
    wg_race_learn(&r->race);        /* only a lap flown in one go is a complete track */
    wg_pass_begin(&r->passes);      /* a gate just flown through is told of again: it is learned anew too */
}

static int next_gate(const wg_racing *r, int64_t ms) {
    if (in_game(r)) return wg_play_again(&r->play, ms) ? 0 : wg_play_next(&r->play, ms);
    if (r->race.learning) return -1;
    return r->race.laps.running ? r->race.laps.next : 0;
}

int wg_racing_needs_track(const wg_racing *r) { return r->now.numbers && !r->race.learning && !r->race.route.n; }

int wg_racing_gates(const wg_racing *r) { return r->race.route.n; }

/* How many gates of that track have their number: all, or only the first one while it is to be flown to play again. */
static int numbered(const wg_racing *r, const wg_route *track, int64_t ms) {
    if (r->now.numbers || (in_game(r) && r->now.game.kind == WG_CHASE)) return track->n;
    return in_game(r) && wg_play_again(&r->play, ms);
}

int wg_racing_signs(const wg_racing *r, int64_t ms, wg_signs *out) {
    const wg_race *race = &r->race;
    const wg_route *track = race->learning ? &race->so_far : &race->route;
    *out = (wg_signs){ track, numbered(r, track, ms), next_gate(r, ms), wg_race_at_finish(race) };
    return out->numbers || out->finish;
}

int wg_racing_board(const wg_racing *r, int64_t ms, wg_board *out) {
    if (!r->now.game.kind && !r->race.learning) return 0;
    if (in_game(r)) wg_scene_make(&r->play, r->now.game.kind, r->records.gates[r->now.game.kind], ms, out);
    else wg_board_make(&r->race, ms, out);
    return 1;
}

int wg_racing_heading(const wg_racing *r, int64_t ms, wg_told *out) {
    if (wg_message_words(&r->message, r->race.route.n, out)) return 1;
    if (wg_timed_over(&r->play.timed, ms)) *out = (wg_told){ "GAME OVER", "", WG_PLAIN };
    else if (in_game(r) && wg_play_asks(&r->play, ms)) *out = (wg_told){ "FLY GATE 1", "TO RESTART", WG_PLAIN };
    else return 0;
    return 1;
}

int wg_racing_learning(const wg_racing *r) { return r->race.learning; }

const wg_box *wg_racing_menu(const wg_racing *r) { return r->now.menu ? &r->now.menu_at : NULL; }

int wg_racing_calls(const wg_racing *r, int64_t ms) { return wg_timed_calls(&r->play.timed, ms); }

void wg_racing_close(wg_racing *r, int64_t ms) {
    if (!r->desk) return;
    end_game(r, ms);
    wg_desk_close(r->desk);
}

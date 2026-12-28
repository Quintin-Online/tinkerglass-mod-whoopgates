/*
 * fly.c — the program behind Show gates: finds the gates' markers in the camera's picture and draws the
 * gates over it, until the switch is pressed again.
 *
 *   fly toggle      ends the running one, else runs
 *   fly learn-first started by the running one: says that a track is to be learned first
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "app.h"
#include "config/setting.h"
#include "fly/display/layer/ar.h"
#include "fly/display/overlay.h"
#include "fly/follow/flight.h"
#include "fly/follow/follow.h"
#include "fly/follow/search.h"
#include "fly/run/clock.h"
#include "fly/run/cost.h"
#include "fly/run/first.h"
#include "fly/run/others.h"
#include "fly/run/pace.h"
#include "fly/run/racing.h"
#include "fly/run/switch.h"
#include "lens/keep.h"
#include "screens/shared/notice.h"
#include "see/picture/panel.h"
#include "see/swing/swing.h"
#include "tg_status.h"
#include "tgc.h"

#define CRASH_S 2
#define AR_WAIT_MS 2000         /* the platform kills a program 3 s after asking it to end */

static const int CRASHES[] = { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE };
static volatile sig_atomic_t stop;
static void on_signal(int s) { (void)s; stop = 1; }

typedef struct { const char *data; char state[TGC_PATH_MAX], status[TGC_PATH_MAX]; } folders;

static int folders_find(folders *f) {
    const char *run = getenv("TG_RUN_DIR");
    f->data = getenv("TG_DATA_DIR");
    if (!f->data || !run) return -1;
    tgc_join(f->state, sizeof f->state, run, TG_FLY_STATE);
    tgc_join(f->status, sizeof f->status, run, TG_FLY_STATUS);
    return 0;
}

/* What Home says. ended: it stays when this program is gone. */
static void say(const folders *f, const char *tone, const char *value, const char *detail, int ended) {
    static const char *last;
    char text[512];
    if (last == value) return;                  /* the folder is on flash: only what is new */
    last = value;
    if (!ended) tgc_log('I', WG_APP, "Show gates: %s", value);
    int n = ended ? 0 : tg_status_self(text, sizeof text);
    snprintf(text + n, sizeof text - (size_t)n, "tone=%s\nvalue=%s\ndetail=%s\nshort=%s\n", tone, value, detail, value);
    tg_status_store(f->status, text);
}

static int fails(const folders *f, const char *why, const char *do_this) {
    tgc_log('E', WG_APP, "gates are not shown: %s", why);
    say(f, "amber", why, do_this, 1);        /* not red: that looks like a crash */
    return 1;
}

/* found: as wg_lens_load */
static const char *lens_first(int found) { return found ? "Calibrate the lens again" : "Calibrate the lens first"; }

/* Over the picture too, for who has the goggles on: unless the lens was calibrated since. */
static void tell_lens(const folders *f) {
    double size[2];
    wg_lens lens;
    if (wg_notice_wait(&stop) < 0) return;
    const int found = wg_lens_load(f->data, size, &lens);
    if (found <= 0) wg_notice_show(lens_first(found), "The gates cannot be shown without it. Open Calibrate lens in the console, then switch Show gates on again.");
}

/* Over the picture too: Race or Gate numbers is on and there is no track yet. From a program of its own, as a message takes the buttons and the signals; on the desk's thread, which is an ordinary one. */
#define LEARN_FIRST "learn-first"
extern char **environ;
static void tell_learn_first(void) {
    pid_t pid;
    const int failed = posix_spawn(&pid, "/proc/self/exe", NULL, NULL, (char *const[]){ "fly", LEARN_FIRST, NULL }, environ);
    if (failed) tgc_log('W', WG_APP, "cannot tell that a track is to be learned first: %s", strerror(failed));
}

/* That program: once the console is closed, if it is still so. */
static int learn_first(const folders *f) {
    if (wg_notice_wait(&stop) == 0 && wg_switch_running(f->state) && wg_setting("learn"))
        wg_notice_show("No track yet", "Fly the track once. When you fly through the first gate again, the track is saved.");
    return 0;
}

typedef struct {
    wg_lens lens;               /* for a picture of lens_size */
    double lens_size[2];
    int no_lens;                /* none to show the gates with */
    wg_flight flight;
    wg_swing swing;
    wg_racing racing;
    wg_panel *panel;
    wg_finder *finder;
    wg_search *search;
    wg_overlay overlay;
    uint8_t *room;              /* for a whole picture */
    wg_cost cost;
} work;

/* What the goggles need back; the rest goes with the process. */
static void give_back(work *w) {
    wg_overlay_close(&w->overlay);
    wg_ar_start();
    wg_racing_close(&w->racing);
}

/* What is needed back most, then the crash takes its way; the alarm ends a process that hangs on it. */
static void on_crash(int sig) {
    signal(sig, SIG_DFL);
    signal(SIGALRM, SIG_DFL);
    alarm(CRASH_S);
    wg_ar_start();
    raise(sig);
}

/* The first picture, or one of another size. 0; -1: the lens is not for its shape; or what main returns. */
static int fit(work *w, const folders *f, const wg_video *v) {
    wg_lens lens;
    if (wg_lens_scale(&w->lens, w->lens_size[0], w->lens_size[1], v->w, v->h, &lens) < 0) return -1;
    wg_flight_begin(&w->flight, &lens, v->w, v->h);
    wg_swing_begin(&w->swing, &lens, v->w, v->h);
    wg_racing_begin(&w->racing);
    free(w->room);
    w->room = malloc((size_t)v->w * (size_t)v->h);
    if (!w->room) return fails(f, "Not enough memory", "See the log");
    return wg_overlay_fit(&w->overlay, v->panel_w, v->panel_h) < 0 ? fails(f, "The overlay cannot be shown", "Is OverLap or PC Display on? See the log") : 0;
}

/* What drawing the gates needs. 0, or what main returns; ar_ours: ar.h */
static int get_ready(const folders *f, work *w, int ar_ours) {
    if (wg_ar_stop(AR_WAIT_MS, ar_ours, &stop) < 0 && !stop) return fails(f, "The overlay cannot be shown", "DJI's AR service does not stop. See the log");
    w->cost.debug = wg_setting("debug");
    const int found = wg_lens_load(f->data, w->lens_size, &w->lens);
    w->no_lens = found <= 0;
    if (w->no_lens) return fails(f, lens_first(found), "Open Calibrate lens");
    w->panel = wg_panel_open();
    w->finder = wg_finder_open(1);
    w->search = wg_search_begin();
    if (!w->panel || !w->finder || !w->search) return fails(f, "The picture cannot be read", "See the log");
    return wg_racing_open(&w->racing, f->data, w->cost.debug, tell_learn_first) < 0 ? fails(f, "Not enough memory", "See the log") : 0;
}

/* seen: v is what the panel shows; fits: as fit(); before: the picture drawn over last */
typedef struct { wg_video v, before; wg_pace pace; int seen, fits; } view;

static void look(work *w, view *p, int64_t now) {
    if (p->seen && !wg_pace_look(&p->pace, now)) return;
    const double from = wg_clock_now();
    p->seen = wg_panel_look(w->panel, &p->v) == 0;
    if (p->seen) wg_cost_add(&w->cost, WG_LOOK, wg_clock_now() - from);
    wg_overlay_place(&w->overlay, wg_panel_place(w->panel));
}

static int same_size(const wg_video *a, const wg_video *b) {
    return a->w == b->w && a->h == b->h && a->panel_w == b->panel_w && a->panel_h == b->panel_h;
}

/* No gates for now. Not the end: DJI's UI may not take its AR service starting now */
static void wait_without(const folders *f, work *w, const char *value, const char *detail) {
    wg_racing_lost(&w->racing, &w->flight, tgc_mono_ms());
    wg_overlay_clear(&w->overlay, &w->cost);
    say(f, "amber", value, detail, 0);
    tgc_sleep_ms(WG_NO_PICTURE_MS);
}

static void take_search(work *w, const wg_video *v, int64_t now) {
    wg_sighting s;
    if (!wg_search_take(w->search, &s)) return;
    wg_cost_search(&w->cost, s.half ? WG_HALF : WG_FULL, s.took_ms, s.all_ms, s.copy_ms, s.n, s.torn);
    if (s.w == v->w && s.h == v->h) wg_flight_hint(&w->flight, s.mark, s.n, now);
}

static void draw_all(work *w, const wg_video *v, int64_t now) {
    wg_board board;
    wg_signs signs;
    const wg_shown_race race = { .signs = wg_racing_signs(&w->racing, &signs) ? &signs : NULL, .board = wg_racing_board(&w->racing, now, &board) ? &board : NULL };
    wg_overlay_draw(&w->overlay, &w->flight, v, &race, &w->cost);
}

static void draw_over(const folders *f, work *w, const wg_video *v, int64_t now) {
    const wg_round began = wg_cost_begin(&w->cost);
    w->cost.pictures++;
    say(f, "green", "On", "Looking for the gates' AprilTags", 0);
    take_search(w, v, now);
    wg_follow(&w->flight, &w->swing, w->panel, v, w->finder, w->room, now, &w->cost);
    wg_racing_see(&w->racing, &w->flight, now);
    draw_all(w, v, now);
    wg_cost_end(&w->cost, &began, w->overlay.shown);
}

/* A picture of another size than the last, or the first. 0, or what main returns */
static int resized(const folders *f, work *w, view *p) {
    tgc_log('I', WG_APP, "picture %d x %d on a panel of %d x %d", p->v.w, p->v.h, p->v.panel_w, p->v.panel_h);
    p->fits = fit(w, f, &p->v);
    return p->fits > 0 ? p->fits : 0;
}

/* The next picture, or a wait for it. 0, or what main returns */
static int next(const folders *f, work *w, view *p) {
    const int64_t now = tgc_mono_ms();
    if (wg_cost_due(&w->cost, now)) wg_cost_tell(&w->cost, w->overlay.shown);
    look(w, p, now);
    if (!p->seen) { wait_without(f, w, "No picture", "Waiting for the drone"); return 0; }
    const int wait = wg_pace_wait(&p->pace, p->v.address, now);
    if (wait) { tgc_sleep_ms(wait); return 0; }
    const int failed = same_size(&p->v, &p->before) ? 0 : resized(f, w, p);
    if (failed) return failed;
    p->before = p->v;
    if (p->fits < 0) wait_without(f, w, "Waiting", "The lens is for a picture of another shape");       /* a video from the Album, or another camera */
    else {
        draw_over(f, w, &p->v, now);
        wg_rest();
    }
    return 0;
}

static int show_gates(const folders *f, work *w, int ar_ours) {
    view p = { 0 };
    int result = get_ready(f, w, ar_ours);
    wg_others *others = w->cost.debug && !result ? wg_others_begin() : NULL;
    if (!result) wg_come_first();
    while (!result && !stop) result = next(f, w, &p);
    wg_others_tell(others);
    if (result) return result;
    wg_cost_tell(&w->cost, w->overlay.shown);
    unlink(f->status);
    return 0;
}

int main(int argc, char **argv) {
    folders f;
    static work w;
    const int message = argc == 2 && !strcmp(argv[1], LEARN_FIRST);
    if (argc != 2 || (!message && strcmp(argv[1], "toggle")) || folders_find(&f) < 0) {
        tgc_log('E', WG_APP, "Show gates is started from the console");
        return 1;
    }
    const pid_t other = message ? 0 : wg_switch_running(f.state);
    if (other) return kill(other, SIGTERM) == 0 ? 0 : 1;
    struct sigaction on = { .sa_handler = on_signal };
    sigaction(SIGTERM, &on, NULL);
    sigaction(SIGINT, &on, NULL);
    sigaction(SIGHUP, &on, NULL);
    if (message) return learn_first(&f);
    signal(SIGCHLD, SIG_IGN);           /* that program's end is not waited for */
    for (int i = 0; i < (int)(sizeof CRASHES / sizeof *CRASHES); i++) signal(CRASHES[i], on_crash);
    const int killed = wg_switch_killed(f.state);
    if (wg_switch_on(f.state) < 0) tgc_log('W', WG_APP, "the switch cannot show that the gates are on");
    int result = show_gates(&f, &w, killed);
    give_back(&w);
    if (w.no_lens) tell_lens(&f);
    unlink(f.state);
    _exit(result);              /* not return: DJI's library is not to clean up (the PC Display bridge too) */
}

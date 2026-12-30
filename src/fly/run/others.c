// SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include "fly/run/others.h"

#include <dirent.h>
#include <limits.h>
#include <sched.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "log/log.h"
#include "log/long_line.h"
#include "text/number.h"
#include "text/write.h"
#include "tgc.h"

#define MOST 2048               /* more than the goggles have threads, 40 bytes each */
#define TOLD 8                  /* so many of them in the line */

typedef struct { int pid, tid, priority; char name[17]; long ticks; } thread;
struct wg_others { int n; int64_t ms; thread at[MOST]; };

/* The so manieth field of a thread's line, by proc(5), from behind the second one, its name. 0, or -1: the line ends before, or it is no number that fits. */
static int field(const char *behind, int which, long long *out) {
    for (int i = 3; i < which; i++) {
        behind += strspn(behind, " ");
        behind += strcspn(behind, " ");
    }
    return wg_number(&behind, INT_MIN, INT_MAX, out);
}

/* proc(5), /proc/pid/task/tid/stat: the name in brackets, 14 and 15 its time, 40 its real-time priority, 41 its policy. 0, or -1: it is gone, or is no real-time one. */
static int thread_of(int pid, int tid, thread *out) {
    char path[TGC_PATH_MAX], name[64], text[1024];
    long long user, system, priority, policy;
    wg_write(name, sizeof name, "/proc/%d/task/%d/stat", pid, tid);
    if (tgc_read(tgc_path(path, sizeof path, name), text, sizeof text) < 0) return -1;
    const char *from = strchr(text, '('), *to = strrchr(text, ')');
    if (!from || !to) return -1;
    if (field(to + 1, 14, &user) < 0 || field(to + 1, 15, &system) < 0 || field(to + 1, 40, &priority) < 0 || field(to + 1, 41, &policy) < 0) return -1;
    out->pid = pid;
    out->tid = tid;
    out->priority = (int)priority;
    out->ticks = (long)(user + system);
    const int all = (int)(to - from - 1), most = (int)sizeof out->name - 1;
    wg_write(out->name, sizeof out->name, "%.*s", all < most ? all : most, from + 1);
    return policy == SCHED_FIFO || policy == SCHED_RR ? 0 : -1;
}

/* The next number a folder of proc has, or 0. */
static int next_of(DIR *d) {
    for (const struct dirent *e; (e = readdir(d));) {
        const char *name = e->d_name;
        long long number;
        if (wg_number(&name, 1, INT_MAX, &number) == 0) return (int)number;
    }
    return 0;
}

static void threads_of(wg_others *o, int pid) {
    char path[TGC_PATH_MAX], name[32];
    wg_write(name, sizeof name, "/proc/%d/task", pid);
    DIR *d = opendir(tgc_path(path, sizeof path, name));
    if (!d) return;
    for (int tid; o->n < MOST && (tid = next_of(d));) o->n += thread_of(pid, tid, &o->at[o->n]) == 0;
    closedir(d);
}

wg_others *wg_others_begin(void) {
    char path[TGC_PATH_MAX];
    wg_others *o = calloc(1, sizeof *o);
    DIR *d = o ? opendir(tgc_path(path, sizeof path, "/proc")) : NULL;
    if (!d) return o;
    for (int pid; (pid = next_of(d));) threads_of(o, pid);
    closedir(d);
    o->ms = tgc_mono_ms();
    return o;
}

static int most_first(const void *a, const void *b) {
    const long x = ((const thread *)a)->ticks, y = ((const thread *)b)->ticks;
    return (x < y) - (x > y);
}

/* From now on ticks is what each did since; 0 for those that are gone. */
static void since(wg_others *o) {
    for (int i = 0; i < o->n; i++) {
        thread now;
        o->at[i].ticks = thread_of(o->at[i].pid, o->at[i].tid, &now) == 0 ? now.ticks - o->at[i].ticks : 0;
    }
    qsort(o->at, (size_t)o->n, sizeof *o->at, most_first);
}

static int cores_allowed(void) {
    cpu_set_t may;
    return sched_getaffinity(0, sizeof may, &may) == 0 ? CPU_COUNT(&may) : 0;
}

void wg_others_tell(wg_others *o) {
    wg_long_line l = { 0 };
    if (!o) return;
    const double seconds = (double)(tgc_mono_ms() - o->ms) / 1e3, tick_ms = 1e3 / (double)sysconf(_SC_CLK_TCK);
    since(o);
    wg_long_line_add(&l, "real-time threads, ms/s: %s", o->n && o->at[0].ticks > 0 ? "" : "none");
    for (int i = 0; i < o->n && i < TOLD && o->at[i].ticks > 0; i++)
        wg_long_line_add(&l, "%s%s %d %.0f", i ? ", " : "", o->at[i].name, o->at[i].priority, (double)o->at[i].ticks * tick_ms / (seconds > 0 ? seconds : 1));
    wg_long_line_add(&l, "; may use %d of %ld cores", cores_allowed(), sysconf(_SC_NPROCESSORS_ONLN));
    wg_log_info("%s", l.text);
    free(o);
}

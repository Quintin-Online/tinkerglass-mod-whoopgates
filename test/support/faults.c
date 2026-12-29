// Failures the host tests cannot cause from outside, linked in with ld's --wrap (unit.ts) and
// switched on by environment variables. SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

#include "napa_core.h"
#include "tg_contract.h"

int __real_fsync(int fd);
int __wrap_fsync(int fd);
void *__real_realloc(void *p, size_t n);
void *__wrap_realloc(void *p, size_t n);
void *__real_malloc(size_t n);
void *__wrap_malloc(size_t n);
void *__real_calloc(size_t k, size_t n);
void *__wrap_calloc(size_t k, size_t n);
int __real_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg);
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg);

/* FAULT_FSYNC: the errno of a disk that does not take what was written; FAULT_FSYNC_OF: only files with this in their path */
int __wrap_fsync(int fd) {
    const char *v = getenv("FAULT_FSYNC"), *of = getenv("FAULT_FSYNC_OF");
    char link[32], path[4096] = "";
    snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
    if (of && readlink(link, path, sizeof path - 1) < 0) abort();
    if (!v || (of && !strstr(path, of))) return __real_fsync(fd);
    errno = atoi(v);
    return -1;
}

/* FAULT_REALLOC: no more memory for what the mod's own code wants to enlarge */
void *__wrap_realloc(void *p, size_t n) { return getenv("FAULT_REALLOC") ? NULL : __real_realloc(p, n); }

/* FAULT_ALLOC=n: the n-th piece of memory the mod's own code asks for is not to be had; n+: nor any after it */
static int none_left(void) {
    static int asked;
    const char *v = getenv("FAULT_ALLOC");
    if (!v) return 0;
    const int n = __atomic_add_fetch(&asked, 1, __ATOMIC_RELAXED), from = atoi(v);
    return n == from || (n > from && strchr(v, '+'));
}
void *__wrap_malloc(size_t n) { return none_left() ? NULL : __real_malloc(n); }
void *__wrap_calloc(size_t k, size_t n) { return none_left() ? NULL : __real_calloc(k, n); }

/* PRIORITY: a file for what is asked for, instead of asking, and for the threads begun, in turn: one takes the priority of the thread that begins it */
static void asked_for(const char *file, const char *what, int a, int b, int c) {
    FILE *f = fopen(file, "a");
    if (!f) return;
    fprintf(f, "%s %d %d %d %s\n", what, a, b, c, gettid() == getpid() ? "first" : "beside");
    fclose(f);
}

/* FAULT_THREAD: no more threads */
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
    const char *file = getenv("PRIORITY");
    if (file) asked_for(file, "thread", 0, 0, 0);
    return getenv("FAULT_THREAD") ? EAGAIN : __real_pthread_create(t, a, f, arg);
}
/* FAULT_MMAP: memory that cannot be mapped */
void *__real_mmap(void *at, size_t n, int prot, int flags, int fd, off_t from);
void *__wrap_mmap(void *at, size_t n, int prot, int flags, int fd, off_t from);
void *__wrap_mmap(void *at, size_t n, int prot, int flags, int fd, off_t from) {
    return getenv("FAULT_MMAP") ? MAP_FAILED : __real_mmap(at, n, prot, flags, fd, from);
}

/* FAULT_FINDER: NAPA cannot make its detector */
napa_detector *__real_napa_create_family(const char *family);
napa_detector *__wrap_napa_create_family(const char *family);
napa_detector *__wrap_napa_create_family(const char *family) { return getenv("FAULT_FINDER") ? NULL : __real_napa_create_family(family); }
/* FAULT_THREADS: nor its threads (napa_core.h: -2) */
int __real_napa_set_threads(napa_detector *d, int threads);
int __wrap_napa_set_threads(napa_detector *d, int threads);
int __wrap_napa_set_threads(napa_detector *d, int threads) { return getenv("FAULT_THREADS") ? -2 : __real_napa_set_threads(d, threads); }
/* FAULT_FIND: no memory while it looks (napa_core.h: -2) */
int __real_napa_detect_options(napa_detector *d, const uint8_t *px, int w, int h, int stride, const napa_params *how, napa_detection *out, int max, int shadows, int smallest_shadow, unsigned options);
int __wrap_napa_detect_options(napa_detector *d, const uint8_t *px, int w, int h, int stride, const napa_params *how, napa_detection *out, int max, int shadows, int smallest_shadow, unsigned options);
int __wrap_napa_detect_options(napa_detector *d, const uint8_t *px, int w, int h, int stride, const napa_params *how, napa_detection *out, int max, int shadows, int smallest_shadow, unsigned options) {
    const char *widths = getenv("SEARCHED");       /* a file for how wide the pictures are that a thread beside the first looks at */
    FILE *f = widths && gettid() != getpid() ? fopen(widths, "a") : NULL;
    if (f) { fprintf(f, "%d\n", w); fclose(f); }
    const char *takes = getenv("SEARCH_TAKES");    /* ms more that such a look takes: as long as on the goggles, each is counted before the next is done */
    if (takes && gettid() != getpid()) usleep((useconds_t)atoi(takes) * 1000);
    return getenv("FAULT_FIND") ? -2 : __real_napa_detect_options(d, px, w, h, stride, how, out, max, shadows, smallest_shadow, options);
}

/* CLOCK: a file with the time the test has let pass, ms. The program's waits are over when it says so, and cost no other
 * time; how long it has waited, with the wait it is in, is in the file's name with .waited. */
void __real_tgc_sleep_ms(int ms);
void __wrap_tgc_sleep_ms(int ms);
void __wrap_tgc_sleep_ms(int ms) {
    static long waited;
    const char *clock = getenv("CLOCK"), *slept = getenv("SLEPT");
    if (slept && gettid() == getpid()) {            /* a file for the first thread's sleeps, ms */
        FILE *f = fopen(slept, "a");
        if (f) { fprintf(f, "%d\n", ms); fclose(f); }
    }
    if (!clock) { __real_tgc_sleep_ms(ms); return; }
    const long until = __atomic_add_fetch(&waited, ms, __ATOMIC_RELAXED);
    char name[4096];
    snprintf(name, sizeof name, "%s.waited", clock);
    FILE *f = fopen(name, "w");
    if (f) { fprintf(f, "%ld\n", until); fclose(f); }
    for (long passed = 0; passed < until;) {
        f = fopen(clock, "r");
        if (!f || fscanf(f, "%ld", &passed) != 1) passed = 0;
        if (f) fclose(f);
        if (passed < until) __real_tgc_sleep_ms(1);
    }
}

/* NO_REAL_TIME: that is refused */
int __real_sched_setscheduler(pid_t pid, int policy, const struct sched_param *p);
int __wrap_sched_setscheduler(pid_t pid, int policy, const struct sched_param *p);
int __wrap_sched_setscheduler(pid_t pid, int policy, const struct sched_param *p) {
    const char *file = getenv("PRIORITY");
    if (getenv("NO_REAL_TIME")) { errno = EPERM; return -1; }
    if (!file) return __real_sched_setscheduler(pid, policy, p);
    asked_for(file, "real time", policy == SCHED_FIFO, (int)pid, p->sched_priority);
    return 0;
}

/* SLOW_SCHEDSTAT: ms that reading what a thread has waited takes. menu_looks: how often the menu's file was read */
atomic_int menu_looks;
long __real_tgc_read(const char *path, char *buf, size_t n);
long __wrap_tgc_read(const char *path, char *buf, size_t n);
long __wrap_tgc_read(const char *path, char *buf, size_t n) {
    const char *v = getenv("SLOW_SCHEDSTAT");
    if (v && strstr(path, "schedstat")) usleep((useconds_t)atoi(v) * 1000);
    if (strstr(path, TG_FILE_POPUP)) atomic_fetch_add(&menu_looks, 1);
    return __real_tgc_read(path, buf, n);
}

/* SEARCH_HOLDS: a thread beside the first keeps a lock for so long, ms */
int __real_pthread_mutex_unlock(pthread_mutex_t *m);
int __wrap_pthread_mutex_unlock(pthread_mutex_t *m);
int __wrap_pthread_mutex_unlock(pthread_mutex_t *m) {
    const char *v = getenv("SEARCH_HOLDS");
    if (v && gettid() != getpid()) usleep((useconds_t)atoi(v) * 1000);
    return __real_pthread_mutex_unlock(m);
}

int __real_setpriority(int which, id_t who, int prio);
int __wrap_setpriority(int which, id_t who, int prio);
int __wrap_setpriority(int which, id_t who, int prio) {
    const char *file = getenv("PRIORITY");
    if (!file) return __real_setpriority(which, who, prio);
    asked_for(file, "nice", which == PRIO_PROCESS, (int)who, prio);
    return 0;
}

/* ALARM_SOON: seconds are hundredths */
unsigned __real_alarm(unsigned s);
unsigned __wrap_alarm(unsigned s);
unsigned __wrap_alarm(unsigned s) { return getenv("ALARM_SOON") ? ualarm(s * 10000, 0) : __real_alarm(s); }

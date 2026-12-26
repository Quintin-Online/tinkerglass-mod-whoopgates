// Failures the host tests cannot cause from outside, linked in with ld's --wrap (unit.ts) and
// switched on by environment variables. SPDX-License-Identifier: AGPL-3.0-or-later
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

#include "napa_core.h"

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

/* FAULT_THREAD: no more threads */
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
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
    return getenv("FAULT_FIND") ? -2 : __real_napa_detect_options(d, px, w, h, stride, how, out, max, shadows, smallest_shadow, options);
}

/* CLOCK: a file with the time the test has let pass, ms. The program's waits are over when it says so, and cost no other
 * time; how long it has waited, with the wait it is in, is in the file's name with .waited. */
void __real_tgc_sleep_ms(int ms);
void __wrap_tgc_sleep_ms(int ms);
void __wrap_tgc_sleep_ms(int ms) {
    static long waited;
    const char *clock = getenv("CLOCK");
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

/* PRIORITY: a file for the priority a thread asks for, and whether it is the program's first; only root gets a higher one */
int __real_setpriority(int which, id_t who, int prio);
int __wrap_setpriority(int which, id_t who, int prio);
int __wrap_setpriority(int which, id_t who, int prio) {
    const char *file = getenv("PRIORITY");
    if (!file) return __real_setpriority(which, who, prio);
    FILE *f = fopen(file, "a");
    if (f) { fprintf(f, "%d %d %d %d\n", which == PRIO_PROCESS, (int)who, prio, gettid() == getpid()); fclose(f); }
    return 0;
}

/* ALARM_SOON: seconds are hundredths */
unsigned __real_alarm(unsigned s);
unsigned __wrap_alarm(unsigned s);
unsigned __wrap_alarm(unsigned s) { return getenv("ALARM_SOON") ? ualarm(s * 10000, 0) : __real_alarm(s); }

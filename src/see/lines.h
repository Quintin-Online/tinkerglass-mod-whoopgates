/*
 * lines.h — memory that other hardware reads or writes past the processor's cache: the picture (the decoder)
 * and the overlay (the display). Only the lines in use are cared for, as the Analog FPV mod does for its radio
 * and its picture (view/radio.c, lines_drop; view/screen.c, LINE_OUT).
 * Arm ARM (DDI 0487), DC CIVAC and DC CVAC: allowed to programs by Linux.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LINES_H
#define WHOOPGATES_LINES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __aarch64__
#define WG_EACH_LINE(how, at, n) \
    for (uintptr_t p_ = (uintptr_t)(at) & ~(uintptr_t)63; p_ < (uintptr_t)(at) + (n); p_ += 64) __asm__ volatile("dc " how ", %0" :: "r"(p_) : "memory")
static inline void wg_lines_drop(const void *at, size_t n) { WG_EACH_LINE("civac", at, n); }      /* before reading */
static inline void wg_lines_out(const void *at, size_t n) { WG_EACH_LINE("cvac", at, n); }        /* after writing */
static inline void wg_lines_done(void) { __asm__ volatile("dsb sy" ::: "memory"); }              /* after the last one */
#else
static inline void wg_lines_drop(const void *at, size_t n) { (void)at; (void)n; }
static inline void wg_lines_out(const void *at, size_t n) { (void)at; (void)n; }
static inline void wg_lines_done(void) { }
#endif

#endif

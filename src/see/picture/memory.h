/*
 * memory.h — which physical addresses are the goggles' memory. Others can be devices: reading there can stop the goggles.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_MEMORY_H
#define WHOOPGATES_MEMORY_H

#include <stdint.h>

#define WG_MEMORY_PARTS 8

/* to: the last address. All zero: none */
typedef struct { int n; struct { uint64_t from, to; } part[WG_MEMORY_PARTS]; } wg_memory;

/* From the text of /proc/iomem: its lines called System RAM. What is reserved in it counts too: the video's pictures are there (01.00.1600). */
void wg_memory_parse(const char *iomem, wg_memory *out);

/* Whether all of so many bytes, from an address on, are in one part of it. */
int wg_memory_holds(const wg_memory *m, uint64_t from, uint64_t size);

#endif

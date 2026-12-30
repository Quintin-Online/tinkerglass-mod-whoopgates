/*
 * write.h — a text written into its place, which has room for so much.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_WRITE_H
#define WHOOPGATES_WRITE_H

#include <stddef.h>

/* As snprintf. What has no room is cut off, and the log says so of the first such text: some are written for every picture. One that cannot be written is empty. */
void wg_write(char *out, size_t room, const char *format, ...) __attribute__((format(printf, 3, 4)));

#endif

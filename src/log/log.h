/*
 * log.h — what the mod tells the goggles' log: every line goes through here, under the mod's name.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LOG_H
#define WHOOPGATES_LOG_H

/* As printf, without the line's end. */
void wg_log_info(const char *format, ...) __attribute__((format(printf, 1, 2)));
void wg_log_warning(const char *format, ...) __attribute__((format(printf, 1, 2)));
void wg_log_error(const char *format, ...) __attribute__((format(printf, 1, 2)));

#endif

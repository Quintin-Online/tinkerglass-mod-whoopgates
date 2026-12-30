/*
 * log.h — what the mod tells the goggles' log: every line goes through here, under the mod's name.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_LOG_H
#define WHOOPGATES_LOG_H

/* As printf, without the line's end. Warnings and errors are faults of the mod or the goggles only: what the user does, or is to do, is told as information. */
void wg_log_info(const char *format, ...) __attribute__((format(printf, 1, 2)));
void wg_log_warning(const char *format, ...) __attribute__((format(printf, 1, 2)));
void wg_log_error(const char *format, ...) __attribute__((format(printf, 1, 2)));

/* The same, and behind it why the last call of the system failed: errno, which stays. Any thread may tell. */
void wg_log_warning_why(const char *format, ...) __attribute__((format(printf, 1, 2)));
void wg_log_error_why(const char *format, ...) __attribute__((format(printf, 1, 2)));

#endif

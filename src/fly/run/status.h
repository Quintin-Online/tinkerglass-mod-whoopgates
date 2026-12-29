/*
 * status.h — what Home and the mod's page say of Show gates (tg_status.h).
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#ifndef WHOOPGATES_STATUS_H
#define WHOOPGATES_STATUS_H

/* file: the status file, of the one status this program has. tone: a colour of tg_status.h; detail: the smaller line. ended: it stays when this program is gone. */
void wg_status_say(const char *file, const char *tone, const char *value, const char *detail, int ended);

#endif

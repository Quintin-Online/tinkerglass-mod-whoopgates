// SPDX-License-Identifier: AGPL-3.0-or-later
#include "text/number.h"

#include <errno.h>
#include <stdlib.h>

int wg_number(const char **at, long long least, long long most, long long *out) {
    char *end = NULL;
    errno = 0;
    const long long number = strtoll(*at, &end, 10);
    if (end == *at || errno == ERANGE || number < least || number > most) return -1;
    *at = end;
    *out = number;
    return 0;
}

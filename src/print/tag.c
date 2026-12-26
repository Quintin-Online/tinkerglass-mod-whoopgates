// SPDX-License-Identifier: AGPL-3.0-or-later
#include "print/tag.h"

#include "napa_core.h"
#include "tg_whoopgates_contract.h"

#define INNER (WG_TAG_CELLS - 2)

int wg_tag_black(int marker, int row, int column) {
    uint64_t white = 0;
    if (row == 0 || column == 0 || row == WG_TAG_CELLS - 1 || column == WG_TAG_CELLS - 1) return 1;
    /* turned by 180 degrees, its first square in the highest of 36 bits (napa_core.h): upright, the first is in the lowest */
    napa_family_code(TG_MARKER_FAMILY, marker, &white);
    return !(white >> ((row - 1) * INNER + column - 1) & 1);
}

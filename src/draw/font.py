#!/usr/bin/env python3
# font.py - writes font.c: the outlines of the characters that are written over the video, from a TrueType font. Needs fontTools.
#   python3 src/draw/font.py ../../device/lib/ui/font/AtkinsonHyperlegible-Bold.ttf > src/draw/font.c
#
# SPDX-License-Identifier: AGPL-3.0-or-later
import sys
from fontTools.pens.basePen import BasePen
from fontTools.ttLib import TTFont

CHARACTERS = "0123456789ABCDEFGHIKLMNOPRSTUWXY.: "
FINE = 2.0      # font units: a curve's points are not further from it


class Points(BasePen):
    """The lines round a glyph, curves as short straight pieces."""

    def __init__(self, glyphs):
        super().__init__(glyphs)
        self.lines = []

    def _moveTo(self, p): self.lines.append([p])
    def _lineTo(self, p): self.lines[-1].append(p)
    def _closePath(self): pass

    def _qCurveToOne(self, c, p):
        a = self.lines[-1][-1]
        bend = abs(a[0] - 2 * c[0] + p[0]) + abs(a[1] - 2 * c[1] + p[1])
        n = max(1, round((bend / (4 * FINE)) ** 0.5 + 0.49))
        for i in range(1, n + 1):
            t = i / n
            self.lines[-1].append(tuple((1 - t) ** 2 * a[k] + 2 * t * (1 - t) * c[k] + t * t * p[k] for k in (0, 1)))


font = TTFont(sys.argv[1])
if font["OS/2"].sCapHeight != 668:
    sys.exit("WG_FONT_CAP in font.h is another font's: here it is %d" % font["OS/2"].sCapHeight)
glyphs, names = font.getGlyphSet(), font.getBestCmap()
digit = max(glyphs[names[ord(d)]].width for d in "0123456789")
print("""// SPDX-License-Identifier: OFL-1.1
// Made by font.py from %s, version %s. Copyright 2020 Braille Institute of America, Inc. See THIRD-PARTY-NOTICES.
#include "draw/font.h"

#include <stddef.h>
""" % (font["name"].getDebugName(4), font["name"].getDebugName(5).split(";")[0].replace("Version ", "")))
rows = []
for i, what in enumerate(CHARACTERS):
    glyph = glyphs[names[ord(what)]]
    pen = Points(glyphs)
    glyph.draw(pen)
    aside = (digit - glyph.width) / 2 if what.isdigit() else 0      # every digit is as wide as the widest
    out = []
    for line in pen.lines:
        at = [(round(x + aside), round(y)) for x, y in line]
        at = [p for k, p in enumerate(at) if p != at[k - 1]]
        out += [len(at)] + [v for p in at for v in p]
    print("static const int16_t outline_%d[] = { %s };" % (i, ", ".join(map(str, out + [0]))))
    rows.append("    { '%s', %d, outline_%d }," % (what, digit if what.isdigit() else glyph.width, i))
print("\nstatic const wg_font_char characters[] = {\n%s\n};\n" % "\n".join(rows))
print("""const wg_font_char *wg_font_of(char what) {
    for (size_t i = 0; i < sizeof characters / sizeof *characters; i++) if (characters[i].what == what) return &characters[i];
    return NULL;
}""")

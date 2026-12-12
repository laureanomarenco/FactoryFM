#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (FACTORY) the project's own mark, after the owner's sketch (assets/ref/FactorYell_LOGO_REF.png)
"""FactorYell: the power-on logo, a factory that is a face lying on its back and yelling, and its name, as polygons.

  gen_scream_logo.py OUT.h

The mark is the sketch tidied up: the saw-tooth roof is the profile (forehead, nose, lip, chin), its window the eye; a
red tongue stands up out of the mouth like a chimney and four red beams burst from it, the yell. The name is set in
Michroma (assets/fonts, SIL OFL 1.1), the big titles' face, whose copy in the firmware has capitals only: "Factor" and
"Yell" two parts, so the yell is red too. Out (firmware/src/ui_signature.h, committed; ui_draw.c sig_fill draws it):
SIG_XY the points (x, y, 1/16 px), SIG_CT each contour's number of points, SIG_PART the first contour of each part (the
face, the tongue, the beams from the mouth outwards, Factor, Yell). A beam's first two points are its end at the mouth.
Needs fontTools (run by hand).
"""
import math
import sys
from pathlib import Path
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.ttLib import TTFont

TARGET_H = 108          # the mark's height on the splash, px
NAME_W = 176            # the name's width, px
FONT = Path(__file__).resolve().parents[1] / "assets" / "fonts" / "Michroma-Regular.ttf"

# the sketch's coordinates (x right, y down)
FACE = [(130, 358), (130, 246), (200, 246), (265, 291), (305, 234), (345, 289), (380, 246), (432, 279), (470, 234),
        (534, 358)]
EYE = [(182, 294), (182, 282), (193, 271), (221, 271), (221, 294)]      # the window, a hole
# the tongue's two sides and its round tip, as quadratic curves: (from), (control), (to) ...
TONGUE = [((417, 269.5), (417, 238), (404, 219)), ((404, 219), (403, 206), (418, 205)),
          ((418, 205), (429, 205), (440, 225)), ((440, 225), (449, 241), (450, 257.5))]
TONGUE_FOOT = (432, 279)                                                # .. down in the mouth's corner
# the beams: (the two corners near the mouth, the two far ones), in the order they burst
BEAMS = [[(388, 170), (414, 170), (404, 46), (378, 46)],
         [(363, 177), (378, 171), (330, 50), (290, 52)],
         [(446, 160), (463, 182), (519, 122), (483, 46)],
         [(342, 189), (360, 174), (235, 80), (214, 106)]]


def quad(a, c, b, n):
    return [((1 - t) ** 2 * a[0] + 2 * t * (1 - t) * c[0] + t * t * b[0],
             (1 - t) ** 2 * a[1] + 2 * t * (1 - t) * c[1] + t * t * b[1]) for t in (k / n for k in range(1, n + 1))]


def word(text):
    """the text's contours (font units, y down) and the x where each letter starts"""
    font = TTFont(FONT)
    gs, cmap, x, out = font.getGlyphSet(), font.getBestCmap(), 0, []
    for ch in text:
        pen, cur = DecomposingRecordingPen(gs), []
        gs[cmap[ord(ch)]].draw(pen)
        conts = []
        for op, a in pen.value:
            if op == "moveTo":
                cur = [a[0]]
            elif op == "lineTo":
                cur.append(a[0])
            elif op == "qCurveTo":
                assert a[-1] is not None
                off, p0 = list(a[:-1]), cur[-1]
                for i, c in enumerate(off):
                    p1 = a[-1] if i == len(off) - 1 else ((c[0] + off[i + 1][0]) / 2, (c[1] + off[i + 1][1]) / 2)
                    cur += quad(p0, c, p1, 3)
                    p0 = p1
            elif op == "closePath":
                conts.append([(x + p[0], -p[1]) for p in cur])
            else:
                raise SystemExit(op)
        out.append(conts)
        x += gs[cmap[ord(ch)]].width
    return out


def main():
    tongue = [TONGUE[0][0]] + [p for a, c, b in TONGUE for p in quad(a, c, b, 5)] + [TONGUE_FOOT]
    parts = [[FACE, EYE], [tongue]] + [[b] for b in BEAMS]
    every = [q for part in parts for c in part for q in c]
    x0, y0 = min(q[0] for q in every), min(q[1] for q in every)
    sc = TARGET_H / (max(q[1] for q in every) - y0)
    w = math.ceil((max(q[0] for q in every) - x0) * sc)
    # (x0, the ground and the roof on whole pixels: the long level edges sharp)
    parts = [[[((x - x0) * sc, (y - y0) * sc) for x, y in c] for c in part] for part in parts]
    letters = word("FactorYell")
    every = [q for g in letters for c in g for q in c]
    nx, ny, nw = min(q[0] for q in every), min(q[1] for q in every), max(q[0] for q in every)
    ns = NAME_W / (nw - nx)
    nh = math.ceil((max(q[1] for q in every) - ny) * ns)
    for a, b in ((0, 6), (6, 10)):
        parts.append([[((x - nx) * ns, (y - ny) * ns) for x, y in c] for g in letters[a:b] for c in g])
    xy, ct, pt = [], [], []
    for part in parts:
        pt.append(len(ct))
        for c in part:
            q = []
            for x, y in c:
                p = (round(x * 16), round(y * 16))
                if not q or p != q[-1]:
                    q.append(p)
            if q[0] == q[-1]:
                q.pop()
            assert 3 <= len(q) < 256 and all(0 <= v < 32768 for p in q for v in p)
            ct.append(len(q))
            xy += [v for p in q for v in p]
    pt.append(len(ct))

    def arr(v):
        return "\n".join("    " + ", ".join(map(str, v[i:i + 20])) + "," for i in range(0, len(v), 20))
    open(sys.argv[1], "w").write(f"""\
/* generated by tools/gen_scream_logo.py: the power-on logo (FactorYell's factory face, yelling, and its name) as polygons.
 * The name's letters: Michroma, Copyright 2011 The Michroma Project Authors, SIL OFL 1.1 (assets/fonts) */
#pragma once
#define SIG_W {w}                       /* the mark, px */
#define SIG_H {TARGET_H}
#define SIG_NAME_W {NAME_W}                  /* the name, px */
#define SIG_NAME_H {nh}
enum {{ SIG_FACE, SIG_TONGUE, SIG_BEAM, SIG_FACTOR = SIG_BEAM + {len(BEAMS)}, SIG_YELL, SIG_NPART }};
static const uint8_t SIG_PART[SIG_NPART + 1] = {{{", ".join(map(str, pt))}}};   /* each part's first contour */
static const uint8_t SIG_CT[{len(ct)}] = {{             /* each contour's points */
{arr(ct)}
}};
static const uint16_t SIG_XY[{len(xy)}] = {{            /* x, y (1/16 px) */
{arr(xy)}
}};
""")
    print(f"{len(ct)} contours, {len(xy) // 2} points, {2 * len(xy) + len(ct)} B; mark {w} x {TARGET_H}, name {NAME_W} x {nh}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (YELL) the project's own mark, after the owner's sketch (assets/ref/FactorYell_LOGO_REF.png)
"""YELL: the power-on logo, a factory that is a face lying on its back and yelling, and its name, as polygons.

  gen_scream_logo.py OUT.h

The mark is the sketch redrawn: the saw-tooth roof is the profile (forehead, nose, lip, chin), its window the eye; a
red tongue stands up out of the mouth like a chimney and five red beams burst from it, the yell. The name is set in
Michroma (assets/fonts, SIL OFL 1.1), the big titles' face: "YE" and "LL" two parts, the LL red. Out (firmware/src/ui_signature.h, committed; ui_draw.c sig_fill draws it):
SIG_XY the points (x, y, 1/16 px), SIG_CT each contour's number of points, SIG_PART the first contour of each part (the
face, the tongue, the beams from the mouth outwards, YE, LL). A beam's first two points are its end at the mouth.
Needs fontTools (run by hand).
"""
import math
import sys
from pathlib import Path
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.ttLib import TTFont

TARGET_H = 108          # the mark's height on the splash, px
NAME_W = 132            # the name's width, px (YELL 1.5.0: "YELL", was "FactorYell" at 176)
FONT = Path(__file__).resolve().parents[1] / "assets" / "fonts" / "Michroma-Regular.ttf"

# (YELL 1.5.0) the owner's choice of the design sheets ("D"): the sketch redrawn geometric. Coordinates x right, y down:
# the back of the head with its eye (a factory window), nose and upper lip in the saw-tooth roof, the mouth's two teeth
# lower, the chin sloping down; the tongue straight up out of the mouth, its root the V of the two teeth around it (it
# comes from inside); five beams, all alike, spread evenly round it (the middle one straight up, as the tongue)
FACE = [(10, 132), (10, 92), (56, 92), (66, 106), (86, 70), (104, 104), (122, 86), (138, 110), (154, 86), (186, 132)]
EYE = [(26, 104), (26, 114), (42, 114), (42, 104)]                       # the window, a hole
TONGUE_X, TONGUE_TOP, TONGUE_W = 138, 78, 10                             # its middle, its tip's centre, its width
MOUTH = ((122, 86), (138, 110), (154, 86))                               # the two teeth's inner edges (the V)
BEAM_C, BEAM_R0, BEAM_R1, BEAM_W0, BEAM_W1, BEAM_SPREAD = (138, 72), 14, 54, 4, 10, 120
BEAM_ORDER = (2, 1, 3, 0, 4)                                             # the order they burst: the middle first


def beams():
    out = []
    for i in BEAM_ORDER:
        a = math.radians(-90 - BEAM_SPREAD / 2 + BEAM_SPREAD * i / 4)
        ux, uy, px, py = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
        cx, cy = BEAM_C
        out.append([(cx + ux * BEAM_R0 + px * BEAM_W0 / 2, cy + uy * BEAM_R0 + py * BEAM_W0 / 2),
                    (cx + ux * BEAM_R0 - px * BEAM_W0 / 2, cy + uy * BEAM_R0 - py * BEAM_W0 / 2),
                    (cx + ux * BEAM_R1 - px * BEAM_W1 / 2, cy + uy * BEAM_R1 - py * BEAM_W1 / 2),
                    (cx + ux * BEAM_R1 + px * BEAM_W1 / 2, cy + uy * BEAM_R1 + py * BEAM_W1 / 2)])
    return out


def tongue():
    """its round tip, its sides down to the teeth, its root along their edges into the V"""
    r, (a, v, b) = TONGUE_W / 2, MOUTH
    xl, xr = TONGUE_X - r, TONGUE_X + r
    yl = a[1] + (v[1] - a[1]) * (xl - a[0]) / (v[0] - a[0])
    yr = v[1] + (b[1] - v[1]) * (xr - v[0]) / (b[0] - v[0])
    tip = [(TONGUE_X + math.cos(t) * r, TONGUE_TOP + math.sin(t) * r) for t in (math.pi * (1 + k / 8) for k in range(9))]
    return tip + [(xr, yr), v, (xl, yl)]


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
    parts = [[FACE, EYE], [tongue()]] + [[b] for b in beams()]
    every = [q for part in parts for c in part for q in c]
    x0, y0 = min(q[0] for q in every), min(q[1] for q in every)
    sc = TARGET_H / (max(q[1] for q in every) - y0)
    w = math.ceil((max(q[0] for q in every) - x0) * sc)
    # (x0, the ground and the roof on whole pixels: the long level edges sharp)
    parts = [[[((x - x0) * sc, (y - y0) * sc) for x, y in c] for c in part] for part in parts]
    letters = word("YELL")
    every = [q for g in letters for c in g for q in c]
    nx, ny, nw = min(q[0] for q in every), min(q[1] for q in every), max(q[0] for q in every)
    ns = NAME_W / (nw - nx)
    nh = math.ceil((max(q[1] for q in every) - ny) * ns)
    for a, b in ((0, 2), (2, 4)):                       # "YE" white, "LL" red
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
/* generated by tools/gen_scream_logo.py: the power-on logo (YELL's factory face, yelling, and its name) as polygons.
 * The name's letters: Michroma, Copyright 2011 The Michroma Project Authors, SIL OFL 1.1 (assets/fonts) */
#pragma once
#define SIG_W {w}                       /* the mark, px */
#define SIG_H {TARGET_H}
#define SIG_NAME_W {NAME_W}                  /* the name, px */
#define SIG_NAME_H {nh}
enum {{ SIG_FACE, SIG_TONGUE, SIG_BEAM, SIG_YE = SIG_BEAM + {len(BEAM_ORDER)}, SIG_LL, SIG_NPART }};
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

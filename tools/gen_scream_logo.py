#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant): the stroke format and the splash this feeds (gen_signature.py)
# (FACTORY) the drawing itself: FactoryFM's own mark
"""FACTORY: the power-on logo, a face looking up and screaming, as strokes.

  gen_scream_logo.py OUT.h [--png PREVIEW.png]

Drawn from geometry (no source image): a head in profile tilted back, its mouth wide open; its outline an edge a
stroke, then a diagonal hatching that fills it (the look of the old mark's factory), an eye left out of the hatching;
then red lines bursting up from the mouth, the scream. Out: the same SIG_PTS format as gen_signature.py (x y bytes
per point, a stroke starting where y has bit 7 set; SIG_N points, SIG_W x SIG_H); the strokes from SIG_RED0 on are
drawn in red (the face is written first, then the scream). Strokes of two points are drawn straight and full width.
Needs numpy and PIL (run by hand: the header is committed, firmware/src/ui_signature.h).
"""
import math
import sys
import numpy as np
from PIL import Image, ImageDraw

TARGET_H = 108          # the mark's height on the splash, px (the canvas is SIG_H + 12 high)
HATCH = 4.2             # x + y step between hatching lines (the pen is ~3.4 px wide)
INSET = 1.8             # px: the hatching stays this far from the outline
SS = 8                  # supersampling of the silhouette mask

# the head in design units (x right, y down; scaled to TARGET_H): a face looking straight up, in profile, its chin on
# the left and the back of its head on the right, the neck upright under it. Clockwise from the throat's foot: the
# throat, the jaw, the chin, the mouth wide open (a notch), the upper lip, the nose, the eye's hollow, the brow, the
# forehead, the skull round to the nape, the back of the neck down to its foot (cropped flat, like the old mark's base)
HEAD = [
    (38, 122), (36, 96), (32, 84), (29, 74), (20, 63), (12, 55), (9, 46),   # the throat, under the jaw, the chin
    (18, 41), (24, 42),                                                 # the lower lip
    (27, 50), (32, 58), (38, 52), (43, 41),                                                 # the open mouth
    (47, 37), (52, 40), (56, 39),                                       # the upper lip, the philtrum
    (54, 30), (57, 19), (61, 18), (68, 33),                             # the nose
    (73, 38), (78, 33),                                                 # the eye's hollow, the brow
    (90, 34), (100, 40), (108, 51), (112, 65), (109, 80),               # the forehead, the skull
    (100, 92), (86, 99), (76, 104), (75, 122),                          # the back of the head, the nape, the neck
]
EYE = (79, 46, 7.0, 2.4, 0.12)      # a closed eye: an ellipse left out of the hatching (cx, cy, rx, ry, angle)
MOUTH = (32, 43)                    # where the scream comes from
# the scream: (angle in degrees, 0 = right, -90 = up; start radius; end radius), the long ones in the middle
RAYS = [(-160, 14, 30), (-140, 12, 42), (-118, 12, 54), (-96, 13, 46), (-74, 14, 56), (-52, 16, 40), (-32, 18, 30)]


def inside(poly, x, y):
    c = False
    n = len(poly)
    for i in range(n):
        (x1, y1), (x2, y2) = poly[i], poly[(i + 1) % n]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            c = not c
    return c


def main():
    out = sys.argv[1]
    xs = [p[0] for p in HEAD]
    ys = [p[1] for p in HEAD]
    rays = []
    for a, r0, r1 in RAYS:
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
        rays.append(((MOUTH[0] + ca * r0, MOUTH[1] + sa * r0), (MOUTH[0] + ca * r1, MOUTH[1] + sa * r1)))
    rx = [p[0] for r in rays for p in r]
    ry = [p[1] for r in rays for p in r]
    x_lo, y_lo = min(xs + rx), min(ys + ry)
    sc = TARGET_H / (max(ys + ry) - y_lo)               # (the whole mark TARGET_H px high)

    def P(x, y):
        return (x - x_lo) * sc + 3, (y - y_lo) * sc + 3
    W = int(math.ceil((max(xs + rx) - x_lo) * sc)) + 6
    H = TARGET_H + 4
    head = [P(x, y) for x, y in HEAD]
    rays = [(P(*a), P(*b)) for a, b in rays]
    ex, ey = P(EYE[0], EYE[1])

    # the silhouette, supersampled, shrunk by INSET, the eye taken out
    m = Image.new("L", (W * SS, H * SS), 0)
    ImageDraw.Draw(m).polygon([(x * SS, y * SS) for x, y in head], fill=255)
    sil = np.array(m) > 127
    inner = sil.copy()
    for _ in range(int(round(INSET * SS))):
        p = np.pad(inner, 1)
        inner = inner & p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:]
    _, _, erx, ery, ea = EYE
    erx, ery = erx * sc, ery * sc
    yy, xx = np.mgrid[0:H * SS, 0:W * SS] / SS
    u = (xx - ex) * math.cos(ea) + (yy - ey) * math.sin(ea)
    v = -(xx - ex) * math.sin(ea) + (yy - ey) * math.cos(ea)
    inner &= (u / erx) ** 2 + (v / ery) ** 2 > 1.0

    strokes = []
    for i in range(len(head)):                          # the outline, an edge a stroke (straight, full width)
        strokes.append([head[i], head[(i + 1) % len(head)]])
    segs = []                                           # the hatching: "/" lines (x + y = c) clipped to inner
    c = 0.0
    while c <= W + H:
        run = []
        for x in np.arange(0, W, 0.25):
            y = c - x
            xi, yi = int(x * SS), int(y * SS)
            ok = 0 <= yi < inner.shape[0] and 0 <= xi < inner.shape[1] and inner[yi, xi]
            if ok:
                run.append((x, y))
            elif run:
                segs.append((run[0], run[-1], c))
                run = []
        if run:
            segs.append((run[0], run[-1], c))
        c += HATCH
    flip = False
    for a, b, _ in sorted(segs, key=lambda t: (t[2], t[0][0])):
        if math.hypot(b[0] - a[0], b[1] - a[1]) < 2.5:
            continue
        strokes.append([b, a] if flip else [a, b])
        flip = not flip
    red0 = len(strokes)
    order = sorted(range(len(rays)), key=lambda i: abs(RAYS[i][0] + 96))   # (the scream from its middle outwards)
    for i in order:
        strokes.append(list(rays[i]))

    pts = []
    for st in strokes:
        for i, (x, y) in enumerate(st):
            xi, yi = int(round(x)), int(round(y))
            assert 0 <= xi < 256 and 0 <= yi < 128, (xi, yi)
            pts.append((xi, yi | (128 if i == 0 else 0)))
    lines = ["/* generated by tools/gen_scream_logo.py: the power-on logo (FACTORY's face, screaming) as strokes */",
             "#pragma once", f"#define SIG_W {W}", f"#define SIG_H {H}", f"#define SIG_N {len(pts)}",
             f"#define SIG_RED0 {red0}               /* the strokes from here on: the scream (the mark's red) */",
             "static const uint8_t SIG_PTS[SIG_N * 2] = {"]
    flat = [str(v) for p in pts for v in p]
    for i in range(0, len(flat), 24):
        lines.append("    " + ", ".join(flat[i:i + 24]) + ",")
    lines.append("};")
    open(out, "w").write("\n".join(lines) + "\n")
    print(f"{len(strokes)} strokes ({len(head)} outline edges, {red0 - len(head)} hatching, {len(rays)} scream), "
          f"{len(pts)} points, {W} x {H}")
    if "--png" in sys.argv:
        k = 4
        pv = Image.new("RGB", ((W + 20) * k, (H + 20) * k), (0, 0, 0))
        d = ImageDraw.Draw(pv)
        for n, st in enumerate(strokes):
            col = (237, 28, 36) if n >= red0 else (246, 243, 234)
            d.line([((x + 10) * k, (y + 10) * k) for x, y in st], fill=col, width=int(2.4 * k))
        pv.save(sys.argv[sys.argv.index("--png") + 1])


if __name__ == "__main__":
    main()

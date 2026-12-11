#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant): the stroke format and the splash this feeds (gen_signature.py)
"""FACTORY: the power-on logo as strokes (the splash writes it as it wrote JIANT's signature).

  gen_factory_logo.py IN.png OUT.h [--png PREVIEW.png]

IN.png: the Factory label's mark, black on white with its red wave (the red wave, the black factory, and text under
it, which is ignored). Out: the same SIG_PTS format as gen_signature.py (x y bytes per point, a stroke starting where y
has bit 7 set; SIG_N points, SIG_W x SIG_H), and SIG_WAVE: the first SIG_WAVE strokes are the wave (the splash draws
them in the mark's red), the rest the factory (its outline, an edge a stroke, then a diagonal hatching that fills it; strokes of two points are drawn straight and full width).
The wave is its measured top and bottom edges, four pens' width apart; the factory its measured skyline (Ramer-Douglas-
Peucker) with its vertical drops; the hatching is clipped to the measured silhouette.
Needs numpy and PIL (run by hand: the header is committed, firmware/src/ui_signature.h).
"""
import sys
import numpy as np
from PIL import Image, ImageDraw

TARGET_H = 108          # the mark's height on the splash, px (the canvas is SIG_H + 12 high)
WAVE_PENS = 4           # parallel strokes that make the band
HATCH = 4.2             # x + y step between hatching lines (a perpendicular gap of HATCH / 1.41 px; the pen is ~3.4 px wide)
INSET = 1.6             # px: the hatching stays this far from the outline


def rdp(pts, eps):
    if len(pts) < 3:
        return pts
    a, b = np.array(pts[0], float), np.array(pts[-1], float)
    ab = b - a
    n = np.hypot(*ab)
    best, bi = -1.0, 0
    for i in range(1, len(pts) - 1):
        p = np.array(pts[i], float)
        d = abs(ab[0] * (p[1] - a[1]) - ab[1] * (p[0] - a[0])) / n if n else np.hypot(*(p - a))
        if d > best:
            best, bi = d, i
    if best > eps:
        return rdp(pts[:bi + 1], eps)[:-1] + rdp(pts[bi:], eps)
    return [pts[0], pts[-1]]


def main():
    src, out = sys.argv[1], sys.argv[2]
    im = np.array(Image.open(src).convert("RGB")).astype(int)
    r, g, b = im[..., 0], im[..., 1], im[..., 2]
    red = (r > 190) & (g < 90) & (b < 90)
    blk = (r < 90) & (g < 90) & (b < 90)
    # the factory: the biggest run of rows with black (the text under it is the other one)
    rows = blk.sum(axis=1)
    runs, s = [], None
    for y, v in enumerate(rows):
        if v and s is None:
            s = y
        if not v and s is not None:
            runs.append((s, y - 1))
            s = None
    if s is not None:
        runs.append((s, len(rows) - 1))
    y0, y1 = max(runs, key=lambda t: rows[t[0]:t[1] + 1].sum())
    sil = blk.copy()
    sil[:y0] = False
    sil[y1 + 1:] = False
    ry, rx = np.nonzero(red)
    sx, sxx = np.nonzero(sil.any(axis=0))[0].min(), np.nonzero(sil.any(axis=0))[0].max()
    top_all, bot_all = ry.min(), y1
    x_lo, x_hi = min(rx.min(), sx), max(rx.max(), sxx)
    sc = TARGET_H / float(bot_all - top_all + 1)
    ox = (x_hi - x_lo + 1) * sc
    W = int(np.ceil(ox)) + 4
    H = TARGET_H + 4

    def X(x):
        return (x - x_lo) * sc + 2

    def Y(y):
        return (y - top_all) * sc + 2

    strokes, nwave = [], 0
    # the wave: its measured edges, WAVE_PENS parallel strokes between them, the pen going back and forth
    cols = np.nonzero(red.any(axis=0))[0]
    xs = list(range(cols.min(), cols.max() + 1, 3))
    tops = [np.nonzero(red[:, x])[0].min() for x in xs]
    bots = [np.nonzero(red[:, x])[0].max() for x in xs]
    for k in range(WAVE_PENS):
        t = (k + 0.5) / WAVE_PENS
        line = [(X(x), Y(tp + (bt - tp) * t)) for x, tp, bt in zip(xs, tops, bots)]
        line = rdp(line, 0.28)
        strokes.append(line if k % 2 == 0 else line[::-1])
        nwave += 1
    # the factory: its outline (the skyline with its drops), closed
    cx = np.nonzero(sil.any(axis=0))[0]
    sky = [(int(x), int(np.nonzero(sil[:, x])[0].min())) for x in cx]
    sky = rdp([(X(x), Y(t)) for x, t in sky], 0.45)
    outline = [(X(cx.min()), Y(y1))] + sky + [(X(cx.max()), Y(y1)), (X(cx.min()), Y(y1))]
    for i in range(len(outline) - 1):                   # (each edge a straight stroke: the splash smooths a longer one's corners away)
        strokes.append([outline[i], outline[i + 1]])
    # the hatching: lines going up to the right ("/"), clipped to the silhouette shrunk by INSET, one stroke each
    inner = sil.copy()
    k = max(1, int(round(INSET / sc)))
    for _ in range(k):                                  # (an erosion by a pixel at a time)
        p = np.pad(inner, 1)
        inner = inner & p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:]
    hs = HATCH / sc
    segs = []
    c = float(sx + (y0 - 0))
    cmax = float(sxx + y1)
    cmin = float(sx + y0)
    c = cmin
    while c <= cmax:                                    # x + y = c, walked along x
        run = []
        for x in np.arange(sx, sxx + 1, 0.25):
            y = c - x
            xi, yi = int(round(x)), int(round(y))
            ok = 0 <= yi < inner.shape[0] and 0 <= xi < inner.shape[1] and inner[yi, xi]
            if ok:
                run.append((x, y))
            elif run:
                segs.append((run[0], run[-1], c))
                run = []
        if run:
            segs.append((run[0], run[-1], c))
        c += hs
    flip = False
    for a, bb, cc in sorted(segs, key=lambda t: (t[2], t[0][0])):
        if np.hypot(bb[0] - a[0], bb[1] - a[1]) * sc < 3.0:
            continue
        p0, p1 = (X(a[0]), Y(a[1])), (X(bb[0]), Y(bb[1]))
        strokes.append([p1, p0] if flip else [p0, p1])
        flip = not flip
    # to bytes
    pts = []
    for st in strokes:
        for i, (x, y) in enumerate(st):
            xi, yi = int(round(x)), int(round(y))
            assert 0 <= xi < 256 and 0 <= yi < 128, (xi, yi)
            pts.append((xi, yi | (128 if i == 0 else 0)))
    lines = ["/* generated by tools/gen_factory_logo.py: the power-on logo (the Factory mark) as strokes */",
             "#pragma once", f"#define SIG_W {W}", f"#define SIG_H {H}", f"#define SIG_N {len(pts)}",
             f"#define SIG_WAVE {nwave}               /* the first strokes: the wave (the mark's red) */",
             "static const uint8_t SIG_PTS[SIG_N * 2] = {"]
    flat = [str(v) for p in pts for v in p]
    for i in range(0, len(flat), 24):
        lines.append("    " + ", ".join(flat[i:i + 24]) + ",")
    lines.append("};")
    open(out, "w").write("\n".join(lines) + "\n")
    print(f"{len(strokes)} strokes ({nwave} wave, {len(outline) - 1} outline edges, hatching the rest), {len(pts)} points, {W} x {H}")
    if "--png" in sys.argv:
        pv = Image.new("RGB", (W * 4, H * 4), (0, 0, 0))
        d = ImageDraw.Draw(pv)
        for n, st in enumerate(strokes):
            col = (237, 28, 36) if n < nwave else (246, 243, 234)
            d.line([(x * 4, y * 4) for x, y in st], fill=col, width=10 if n else 10)
        pv.save(sys.argv[sys.argv.index("--png") + 1])


if __name__ == "__main__":
    main()

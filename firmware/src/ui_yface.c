/* SPDX-License-Identifier: GPL-3.0-only */
/* (YELL 1.5.0) the one face every drawing shares (the owner's design sheets, docs/hojas-YELL): a head that yells.
 * A skull, its jaw dropping as the mouth opens, ears, a nose, the eyes (dots; shut on a hit; angry brows as it yells),
 * the mouth from a line to a shout (teeth, the tongue), and a crest or a haircut on top (YC_*), long as it is loud and
 * swinging with t. Antialiased lines (ui_organic.c og_line, Q4 = 1/16 px) and filled rows (cv_rect) only: nothing kept,
 * all from the arguments. Included by ui_graph.c before ui_engvis.c. Used by HOME (ui_lzhome.c: ECO's punks,
 * BEING, ROUTES) and the engines' pages (ui_engvis.c) */
enum { YC_NONE, YC_MOHAWK, YC_SPIKES, YC_FRINGE, YC_QUIFF, YC_BEANIE, YC_BOB, YC_BUNS, YC_STATIC };
enum { YF_SHUT = 1, YF_SLEEP = 2, YF_UP = 4, YF_WOMAN = 8 };
enum { YF_SHORT = 16 };                                 /* (the crest half as long: FM6's colony) */
#define YF_RED 0xE8E4u                                  /* the yell's red (ui_draw.c SPL_RED) */
#define YF_ORANGE 0xEC63u                               /* the beanie's (the FACTORY palette's orange, #EC8C1C) */
#define YF_PINK 0xE2B2u                                 /* (#E256 96: the palette's magenta) */
#define YF_TURN 65536u                                  /* (a whole turn, og_sin's 16 bits) */
#define YF_DEG(d) ((uint32_t)((d) * 65536 / 360) & 0xFFFFu)
/* (YELL 1.5.0) the cast, a track each (and FM6's six operators) (the owner's sheets): PUNK (a yellow mohawk), LIBERTY (pink spikes), CHELSEA
 * (shaved, a fringe), ROCKABILLY (a red quiff), BOB (bangs), GORRO (an orange beanie); 4 bits a track: bit 0 a woman,
 * bits 1..3 the haircut (ui_yface.c YC_*) */
#define YF_CAST_OF(w, h) ((uint32_t)(w) | (uint32_t)(h) << 1)
#define YF_CAST (YF_CAST_OF(0, YC_MOHAWK) | YF_CAST_OF(1, YC_SPIKES) << 4 | YF_CAST_OF(1, YC_FRINGE) << 8 | \
                  YF_CAST_OF(0, YC_QUIFF) << 12 | YF_CAST_OF(1, YC_BOB) << 16 | YF_CAST_OF(0, YC_BEANIE) << 20)
static const uint16_t YF_HAIR[6] = {0xF742u, YF_PINK, 0x8410u, YF_RED, 0x9A66u, YF_ORANGE};   /* (yellow, pink,
                                                         * grey stubble, red, chestnut, orange) */
static int yf_bw(void) { return ux.mono || settings.palette == UI_BW_INDEX; }
static uint16_t yf_c(uint16_t c) { return yf_bw() ? ux_gray(ux_luma(c) >> 3) : c; }   /* (MONO: its grey) */
/* a ring (Q4: centre, radii), n segments, from angle a0 over span (16 bits: 65536 a turn) */
static void yf_arc(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t a0, uint32_t span, uint32_t n, uint16_t c)
{
    int32_t px = 0, py = 0;
    uint32_t i;
    for (i = 0; i <= n; i++) {
        uint32_t a = (a0 + span * i / n) & 0xFFFFu;
        int32_t x = cx + ((rx * og_cos(a)) >> 15), y = cy + ((ry * og_sin(a)) >> 15);
        if (i) og_line(px, py, x, y, c);
        px = x; py = y;
    }
}
/* a filled ellipse (Q4), whole pixel rows: the tongue, the beanie, the lips */
static void yf_disc(int32_t cx, int32_t cy, int32_t rx, int32_t ry, int32_t ytop, int32_t ybot, uint16_t c)
{
    int32_t y, y0 = (cy - ry) >> 4, y1 = (cy + ry) >> 4;
    if (ry < 8) ry = 8;
    for (y = y0; y <= y1; y++) {
        int32_t dy = y * 16 + 8 - cy, w;
        if (y * 16 < ytop || y * 16 > ybot) continue;
        if (dy * dy >= ry * ry) continue;
        w = (int32_t)isqrt32((uint32_t)(ry * ry - dy * dy)) * rx / ry;
        cv_rect((cx - w + 8) >> 4, y, ((cx + w + 8) >> 4) - ((cx - w + 8) >> 4) + 1, 1, c);
    }
}
/* a spike from (bx, by) at angle a (degrees from up, clockwise), length l, half width hw at its base (Q4) */
static void yf_spike(int32_t bx, int32_t by, int32_t a, int32_t l, int32_t hw, uint16_t c)
{
    int32_t s = og_sin(YF_DEG(a)), co = og_cos(YF_DEG(a));
    int32_t tx = bx + (l * s >> 15), ty = by - (l * co >> 15), nx = hw * co >> 15, ny = hw * s >> 15;
    og_line(bx - nx, by - ny, tx, ty, c);
    og_line(bx + nx, by + ny, tx, ty, c);
}
/* the head at (cx, cy) Q4, radius r Q4; m the mouth (0 shut .. 256 a full yell); crest YC_*, its colour hc; col the
 * head's line; fl YF_*; t a phase (16 bits) the crest swings with */
static void yf_head(int32_t cx, int32_t cy, int32_t r, int32_t m, uint32_t crest, uint16_t col, uint16_t hc, uint32_t fl, uint32_t t)
{
    int32_t jaw = r + r * m * 35 / 25600, w = fl & YF_WOMAN ? r * 92 / 100 : r, i, d;
    int32_t sw = og_sin(t & 0xFFFFu) >> 11;              /* (-16 .. 16: the crest's swing, degrees) */
    int32_t ey = cy - r * 8 / 100, my, mw, mh, ck = fl & YF_SHORT ? 128 : 256;
    uint16_t ink = col;
    if (m < 0) m = 0;
    if (m > 256) m = 256;
    if (fl & YF_SLEEP) m = 0;
    hc = yf_c(hc);
    /* hair behind the head: the bob */
    if (crest == YC_BOB) {
        yf_arc(cx, cy - r / 20, w * 120 / 100, r * 115 / 100, 0x8000u, 0x8000u, 14, hc);
        og_line(cx - w * 120 / 100, cy - r / 20, cx - w * 120 / 100, cy + r * 85 / 100, hc);
        og_line(cx + w * 120 / 100, cy - r / 20, cx + w * 120 / 100, cy + r * 85 / 100, hc);
    }
    /* the skull (the upper half) and the jaw (the lower, dropping with the mouth) */
    yf_arc(cx, cy, w, r, 0x8000u, 0x8000u, 12, col);
    yf_arc(cx, cy, w * 90 / 100, jaw, 0, 0x8000u, 12, col);
    og_line(cx - w, cy, cx - w * 90 / 100, cy, col);
    og_line(cx + w, cy, cx + w * 90 / 100, cy, col);
    if (r >= 7 * 16)                                     /* the ears (on a head big enough) */
        for (d = -1; d <= 1; d += 2)
            yf_arc(cx + d * w * 96 / 100, cy + r / 10, r * 15 / 100, r * 23 / 100, 0, YF_TURN, 6, col);
    /* the crest / the haircut */
    switch (crest) {
    case YC_MOHAWK:
        for (i = -2; i <= 2; i++) {
            int32_t a = i * 22, bx = cx + (r * og_sin(YF_DEG(a)) >> 15) * 55 / 100, by = cy - (r * og_cos(YF_DEG(a)) >> 15);
            int32_t l = (r * (80 + m * 60 / 256 + (i == 0 ? 30 : i == 1 || i == -1 ? 15 : 0)) / 100) * ck >> 8;
            yf_spike(bx, by, a + sw * (256 + m) / 256, l, r * 13 / 100, hc);
        }
        break;
    case YC_SPIKES:
    case YC_STATIC:
        for (i = 0; i < (crest == YC_STATIC ? 13 : 9); i++) {
            int32_t n = crest == YC_STATIC ? 13 : 9, a = -84 + i * 168 / (n - 1);
            int32_t bx = cx + (w * 90 / 100 * og_sin(YF_DEG(a)) >> 15), by = cy - (r * 90 / 100 * og_cos(YF_DEG(a)) >> 15);
            int32_t jit = crest == YC_STATIC ? (int32_t)((t * (uint32_t)(i * 2654435761u)) >> 27) - 16 : 0;
            int32_t l = (r * (70 + m * 45 / 256 + jit) / 100) * ck >> 8;
            yf_spike(bx, by, a + sw * (128 + m) / 256, l, r * 14 / 100, hc);
        }
        break;
    case YC_FRINGE:                                      /* chelsea: shaved, a short fringe */
        for (i = 0; i < 5; i++) {
            int32_t fx = cx - w * 55 / 100 + i * w * 27 / 100;
            og_line(fx, cy - r * 86 / 100, fx - r / 12, cy - r * 38 / 100 + (sw * r >> 9), hc);
        }
        break;
    case YC_QUIFF: {                                     /* rockabilly: a filled quiff, higher as it yells */
        int32_t q = (r * (60 + m * 30 / 256) / 100) * ck >> 8;
        for (i = 0; i < 6; i++)                          /* (filled with strokes: from the brow up and forwards) */
            og_quad(cx - w * 85 / 100 + i * w * 14 / 100, cy - r * 60 / 100, cx - w * 30 / 100 + i * w * 10 / 100,
                    cy - r - q, cx + w * (55 + i * 6) / 100, cy - r * (85 + i * 3) / 100 - q * (6 - i) / 8, hc, 6);
        break;
    }
    case YC_BEANIE:                                      /* an orange beanie down to the brows, its fold, its pompom */
        yf_disc(cx, cy - r * 30 / 100, w * 104 / 100, r * 104 / 100, -0x7FFFFFFF, cy - r * 30 / 100, hc);
        yf_disc(cx, cy - r * 36 / 100, w * 108 / 100, r * 12 / 100, -0x7FFFFFFF, 0x7FFFFFFF, ux_mix(hc, T_BG, 25));
        yf_disc(cx, cy - r * 140 / 100, r * 20 / 100, r * 20 / 100, -0x7FFFFFFF, 0x7FFFFFFF, hc);
        break;
    case YC_BOB:                                         /* the bob's bangs */
        og_line(cx - w * 95 / 100, cy - r * 30 / 100, cx, cy - r * 45 / 100, hc);
        og_line(cx, cy - r * 45 / 100, cx + w * 95 / 100, cy - r * 30 / 100, hc);
        break;
    case YC_BUNS:
        for (d = -1; d <= 1; d += 2) yf_arc(cx + d * w * 75 / 100, cy - r * 95 / 100, r * 33 / 100, r * 33 / 100, 0, YF_TURN, 8, hc);
        break;
    default:
        break;
    }
    /* the eyes: dots; shut (a hit, asleep) a line; yelling: angry brows */
    for (d = -1; d <= 1; d += 2) {
        int32_t ex = cx + d * w * 38 / 100, s = r >= 18 * 16 ? 3 : 2;
        if (fl & (YF_SHUT | YF_SLEEP) || m > 150) {
            og_line(ex - r * 17 / 100, ey + d * r / 40, ex + r * 17 / 100, ey - d * r / 40, ink);
        } else {
            int32_t Y = (ey - ((fl & YF_UP) ? r / 4 : 0) + 8) >> 4;
            cv_rect(((ex + 8) >> 4) - s / 2, Y - s / 2, s, s, ink);
        }
        if (m > 150 && !(fl & YF_SLEEP))                 /* (the brows down to the nose: angry) */
            og_line(ex - d * r * 18 / 100, ey - r * 30 / 100, ex + d * r * 16 / 100, ey - r * 18 / 100, ink);
    }
    if (r >= 9 * 16) {                                   /* the nose */
        og_line(cx, cy + r * 5 / 100, cx - r * 8 / 100, cy + r * 30 / 100, ink);
        og_line(cx - r * 8 / 100, cy + r * 30 / 100, cx + r * 2 / 100, cy + r * 32 / 100, ink);
    }
    /* the mouth */
    my = cy + r * (55 + m * 20 / 256) / 100;
    if (m < 30 || (fl & YF_SLEEP)) {
        og_line(cx - r * 25 / 100, my, cx + r * 25 / 100, my, ink);
        return;
    }
    mw = r * (28 + m * 18 / 256) / 100;
    mh = r * (8 + m * 50 / 256) / 100;
    if (mh < 16) mh = 16;
    if (m > 128 && !yf_bw())                             /* the tongue */
        yf_disc(cx, my + mh * 45 / 100, mw * 50 / 100, mh * 35 / 100, -0x7FFFFFFF, 0x7FFFFFFF, YF_RED);
    yf_arc(cx, my, mw, mh, 0, YF_TURN, 12, ink);
    if (m > 128 && r >= 9 * 16)                          /* the teeth */
        og_line(cx - mw * 70 / 100, my - mh * 62 / 100, cx + mw * 70 / 100, my - mh * 62 / 100, ink);
}
/* hair from the skull's top out to a wave (the engines' crests): n samples w (Q12, +-4096) over 150 degrees, a strand
 * every step-th, each r * l0 / 256 long plus its sample x amp (Q4); their tips bent by bend degrees (PHASE's DCW) */
static void yf_wcrest(int32_t cx, int32_t cy, int32_t r, const int16_t *w, uint32_t n, uint32_t step, int32_t l0, int32_t amp,
                      int32_t bend, uint16_t c)
{
    int32_t px = 0, py = 0;
    uint32_t i;
    for (i = 0; i < n; i++) {
        uint32_t a = YF_DEG(195) + (uint32_t)YF_DEG(150) * i / (n - 1u), at = (a + (uint32_t)YF_DEG(bend)) & 0xFFFFu;
        int32_t L = r + (r * l0 >> 8) + ((w[i] * amp) >> 12), x, y;
        if (L < r * 21 / 20) L = r * 21 / 20;
        x = cx + ((og_cos(at) * L) >> 15);
        y = cy + ((og_sin(at) * L) >> 15);
        if (i % step == 0u) {
            int32_t bx = cx + ((og_cos(a) * r) >> 15), by = cy + ((og_sin(a) * r) >> 15);
            if (bend)
                og_quad(bx, by, cx + ((og_cos(a) * ((r + L) / 2)) >> 15), cy + ((og_sin(a) * ((r + L) / 2)) >> 15), x, y, c, 4);
            else
                og_line(bx, by, x, y, c);
        }
        if (i) og_line(px, py, x, y, c);
        px = x; py = y;
    }
}

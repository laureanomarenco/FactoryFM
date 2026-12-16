/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* (JIANT 0.9.4) Three engines draw their own creature where every other engine draws its being (ui_being.c): EDIT's
 * SOUND (ui_lzedit.c graph_sound_lz, on the left) and HOME's BEING (ui_lzhome.c, large in the middle); DRUM-X's kit
 * on EDIT > KIT and SOUND 1..4 (the whole panel), the colony staying on KIT 2, KIT 3 and X-MOD. Line art only,
 * antialiased (ui_organic.c og_line), in the beings' thermal colours (bg_col: heat_col; GREY and MONO their greys),
 * from small point tables (int8) and the synthesis state the UI already reads; nothing in the audio path. Each moves
 * only with its sound: in silence it rests (its time runs with the level, as the beings').
 *   VOICE   (0.9.9, "Tracto vivo") the vocal tract, close (the mouth and the neck; the crown off the panel): the head's
 *           outline a faint ghost, the tract a glowing tube of two walls from the lips over the palate and the velum
 *           down the pharynx to the glottis, the trachea under it. The tongue (the tube's floor) takes its height from
 *           F1 and its front / back from F2 (the vowel sounding: sing_view's formants with WORDS on, VOWEL / VOWEL2 /
 *           TALK without), the jaw opens down (and forward) with F1, the lips round (o u w sh) or close (p b m), the
 *           lower lip on the teeth (f v), the tongue's tip, blade or body on the place of the consonant (sing.c
 *           PHON[].place), hot where it closes; the velum drops for m n ng and a branch to the nose opens. The voicing
 *           sends glottal pulses up the tube (each a bulge, through the nose with m n ng), shakes the vocal folds (a V
 *           opening and shutting) and sends sound waves out of the mouth (the nose); turbulence at the constriction for
 *           the frication (s sh f x, the bursts) and at the glottis for the aspiration (h, BREATH); a damped nod at each
 *           vowel's onset (WORDS off: a note's), a slow sway and breath with the level.
 *   ANIMAL  a creature between a bird, an insect and a mammal: its outline, legs, wing, antennae / ears / crest are
 *           the same points in the three (VX_AN), mixed by weights that glide (a metamorphosis, ~0.6 s) to the MODE's
 *           animal (CMOS WHSTL a bird, PULSE WING an insect, GLOTT a mammal), leaned by SIZE past its presets' sizes
 *           (smaller: towards the insect; larger: the mammal) and stirred by CHAOS. With the call (each voice's syllable envelope, CMOS's
 *           chirp gate, WHSTL's syrinx amplitude): the beak / jaw opens and the throat (syrinx, larynx) swells, the
 *           wings buzz at the pulse rate (PULSE, WING), the legs stridulate, the ribs breathe (GLOTT).
 *   DRUM-X  the kit as a colony of small beings with eyes and a mouth, standing as a drum kit does: the kick large in
 *           the middle (its core hot), the snare flat on its stand, the toms on little legs, the hi-hat two shells (CH
 *           together, OH the top one lifted, its mouth open), the crash on a long stem and the cowbell a small head (BELL),
 *           the clap two little ones clapping together, the rim (RS) a spark on the snare's edge. A hit squashes its
 *           being (springing back), shuts its eyes and opens its mouth in a shout, as hard as the hit (the lane's own
 *           envelope: its velocity, its accent; it recovers with the sound's DECAY): a GHOST a small squash, a FLAM two
 *           (its hit to come a shadow), a ratchet repeated squashes. On EDIT > KIT (EDIT 1) the sound last struck named
 *           over it; on SOUND 1..4 the sound edited lit and named; HOME's BEING for a DRUM track. KIT 2, KIT 3 and
 *           X-MOD keep the colony of 0.5 (ui_being.c graph_colony: a being per sound, in two rows).
 * (JIANT 0.9.6) Six more, ported from the approved mock-up (the family's): line art in the same thermal colours (the JIANT
 * palette: DRUM-X's ramp, the mock-up's; the others as the beings), each moving only with its sound, the bichos' face
 * (vx_face) and outline (vx_blob) shared with DRUM-X's beings:
 *   ANALOG  CÉLULA: a cell whose membrane (three isotherms) is two cycles of the oscillators (WAVE, MORPH, DETUNE, MIX,
 *           NOISE, INT) through the filter (CUT on the note, RES) and DRIVE, in polar form; spikes where DRIVE clips it, a
 *           ring at CUT glowing and spreading with RES, cilia with NOISE, the two oscillators orbiting at DETUNE's beat
 *   FM6     COLONIA: the six operators as bichos wired as the algorithm (FM6_CELL, fm6_routes: carriers on the output's
 *           floor, modulators above), each as large and hot as its LEVEL times its envelope now (the sounding notes'),
 *           its spikes its RATIO, pulses down the wires, FB a curled tail; on EDIT, on OPERATOR / OPERATOR 2 (the
 *           operator picked in the accent, DETUNE a shimmer) and HOME. OP ENV: the envelope, its bicho riding it
 *   WHEEL   TUBÍCOLAS: nine tube worms, one a drawbar, as tall as its level (the digits under them), their crowns as
 *           many tentacles as the harmonic; the rotor a current bending them (its real phase and speed), PERC the
 *           worm it strikes, CLICK bubbles, DUST motes
 *   NOISE   ENJAMBRE: a swarm of protozoa round a queen with a face: COLOR their walk (white jitter .. brown drift), FREQ
 *           their swirl and the ring they keep, PEAK how tight; DUST's impulses flare them; LFSR / META the register
 *           marching in columns, one a bit
 *   PHASE   CARACOL: a snail whose shell's chambers sit at the bent phase (WAVE / WAVE2 at DCW, crowding where it
 *           rushes), the foot's sole the wave, FB frays the spiral, SUB its outer whorl, the eyestalks pulling in on a
 *           note; the second line a little one following (RING a thread)
 *   LOFI    ORGANISMO DE CIRCUITO: a caterpillar whose two skins are the last 256 samples out (the scope's: nothing more
 *           from the audio), 8 segments the byte's bits (BYTE: the highest next to the head; the legs lift with their bit,
 *           the antennae the two lowest), lit by the wave's level elsewhere (FLOAT, PLS TRI SAW NOIS WRAM). (0.9.10, V1
 *           "DIP") CHIP sets how far it has turned into a chip, gliding there (~0.6 s): 8BIT / FULL the organism, 4BIT and
 *           STEP half way, 4B/2 nearly, 1BIT a DIP seen from above (back and belly the long edges, the back legs the top
 *           row of pins and the front ones the bottom row, each jutting with its bit, the rings the die's pads, the head
 *           folded into the notch with pin 1's dot, the wave two traces on the die), its skins stair-stepped to the bits.
 *           The other knobs: DUTY the rings' width, ALGO the formula's bits on the back (on the chip a ROM), WAV# the
 *           table as spines, CRUSH / GRIT a stutter (the drawing held 1..6 frames) and flat steps on the skin, VAR the
 *           segments scrambled, DECAY (STEP) the rings dimming as the 4-bit volume falls, MOTION the crawl's speed, VIB a
 *           wave and a shiver, FEEDBK two echoes of older samples, BEND the segments crowding to the head, MASK the
 *           picture torn in bands, LOOP the segments repeating and the tail curling; the FILTER: LP as it was, HP the
 *           insides gone and cilia growing with CUT, BP only the body's middle, COMB a double skin, a closed CUT blurring
 *           and swelling it, RES ringing contours and the peak's ring; DIST the skin clipped with spikes, MORPH the head's
 *           species
 * Each takes a rectangle (vx_draw: EDIT's left panel, HOME's middle, or a whole panel) and scales to it.
 * State: vxs (in the pool: no global of the RAM region moves). MENU > ANIM OFF: they rest. */
#define VX_POOL __attribute__((section(".pool")))
#define VX_CODE __attribute__((noinline))                 /* (each creature its own function: its size on its own) */
#define VX_NE 9                                          /* the creatures: VOICE ANIMAL DRUM-X ANALOG FM6 WHEEL NOISE PHASE LOFI */
#define VX_NSW 56                                        /* NOISE's swarm (the mock-up's 84: its cost) */
typedef struct { int32_t cx, cy, s; } vxf_t;            /* a unit (Q4: 16) -> Q4 px: c + u * s / 256 */
static struct {
    uint32_t tm[VX_NE], fr[VX_NE];                       /* each one's time (it runs with its sound), the frame it ran */
    int32_t en[VX_NE];                                   /* its level now (0..256) */
    uint32_t mt[VX_NE], ms[VX_NE];                       /* (0.9.6) the mock-up's time (Q8 frames, 30 a second: with the sound), ms */
    uint32_t nage[VX_NE], nms[VX_NE];                    /* .. the newest note seen (voice_t.age), when it came (fm1_ms) */
    int16_t wv[256];                                     /* ANALOG's / PHASE's two cycles; LOFI's last 256 samples out (Q12) */
    int16_t sw[VX_NSW][5];                               /* NOISE: the swarm (x y vx vy Q8 units, its flare Q8) */
    uint32_t rs, swt;                                    /* .. its random state, the mock-up frames it has run */
    uint32_t rph[2], bub[9], fhold;                      /* WHEEL: the rotors as last seen sounding, CLICK's bubbles; OP ENV's hold */
    int16_t bd[8];                                       /* LOFI: the byte's bits, slewed (0..256) */
    uint32_t crawl, cmt;                                 /* .. its crawl (16-bit turns), the time it was taken at */
    int16_t lm;                                          /* .. (0.9.10) the morph to the chip (Q8, gliding to CHIP's; -1 unset) */
    uint8_t lst;                                         /* .. the mock-up frame its samples were last taken (the stutter) */
    int16_t dal, frel;                                   /* lines drawn this much fainter (256 - alpha); OP ENV: the release from */
    int16_t art[11];                                     /* VOICE: the articulation, slewed (vx_voice) */
    int16_t mw, mh;                                      /* .. (YELL 1.5.0) the mouth's half width and height now (Q4 px) */
    int16_t js, jc, hs, hc, hk;                          /* .. the jaw's turn (sin, cos Q15) about the condyle; the head's
                                                          * about the neck (the nod and the sway), its breath (Q15, - 1) */
    int32_t nod, nodv;                                   /* .. the nod (Q15 rad) and its speed: a damped spring, struck at a
                                                          * vowel's onset (WORDS off: a note's) */
    uint32_t vmt, vph;                                   /* .. the mock-up's frames it has stepped; the sway's / breath's phase */
    uint16_t pw[2][4];                                   /* .. the glottal pulses (how far up the tract, Q16; 0 none), the
                                                          * waves leaving (their radius, Q4 units; 0 none) */
    uint8_t wh[4], pwn[2], pwi[2], pwk[2], vow;          /* .. the waves' heat; the pulses' / waves' nose bits, the next slot
                                                          * of each, the frames since the last; a vowel (1), its onset to come (2) */
    int16_t w[3];                                        /* ANIMAL: bird insect mammal weights (0..256) */
    uint8_t age[8], last;                                /* DRUM-X: each lane's age seen; the lane struck last */
    uint32_t hitm[8], tl[8], kms;                        /* .. its last hit (fm1_ms), its being's time; the ms drawn */
    uint8_t kc;                                          /* .. drawing it (its colours: vx_col) */
    uint8_t init;
} vxs VX_POOL;

/* DRUM-X's beings in the thermal ramp of the mock-up the kit was chosen from (cyan blue violet red orange yellow white:
 * the 0.6's, the JIANT palette); every other palette as the beings (bg_col) */
static const uint8_t VK_HP[8] = {0, 26, 51, 82, 118, 154, 200, 255};
static const uint16_t VK_HC[8] = {0x29ADu, 0x42B3u, 0x5D1Bu, 0x7DAAu, 0xF742u, 0xEC63u, 0xE2B2u, 0xFFFFu};   /* (YELL: the
                                                         * cover's indigo sky green yellow orange magenta, white) */
static uint16_t vx_col(int32_t h)
{
    uint32_t k = 0;
    if (h < -1)                                          /* (0.9.6: -2 the theme's: the operator picked, the mock-up's) */
        return T_THEME;
    if (h < 0)                                           /* (a muted sound: dim, as the colony's) */
        return ux.mono || settings.palette == UI_BW_INDEX ? ux_gray(ux_luma(T_DIM) >> 3) : T_DIM;
    h = clamp(h, 0, 255);
    if (!vxs.kc || settings.palette != UI_JIANT_INDEX)
        return bg_col(h);
    while (k < 6u && h > VK_HP[k + 1u]) k++;
    return ux_mix(VK_HC[k], VK_HC[k + 1u], (h - VK_HP[k]) * 100 / (VK_HP[k + 1u] - VK_HP[k]));
}
/* (0.9.7) HOME's beings (ui_lzhome.c, variant A): the same ramp on JIANT, every other palette as the beings (bg_col) */
static uint16_t vk_heat(int32_t h)
{
    uint32_t k = 0;
    h = clamp(h, 0, 255);
    if (settings.palette != UI_JIANT_INDEX)
        return bg_col(h);
    while (k < 6u && h > VK_HP[k + 1u]) k++;
    return ux_mix(VK_HC[k], VK_HC[k + 1u], (h - VK_HP[k]) * 100 / (VK_HP[k + 1u] - VK_HP[k]));
}
static void vx_line(const vxf_t *f, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t h)
{
    int32_t X0 = f->cx + ((x0 * f->s) >> 8), Y0 = f->cy + ((y0 * f->s) >> 8);
    int32_t X1 = f->cx + ((x1 * f->s) >> 8), Y1 = f->cy + ((y1 * f->s) >> 8);
    og_line_a(X0, Y0, X1, Y1, vx_col(h), 256 - vxs.dal);
}
/* a smooth curve through n points (Q4 units, x y pairs): quadratic arcs from midpoint to midpoint, each point their
 * control; closed or open (from the first point to the last). vx_bez: its 1 + 3 e points into o (e: its arcs, returned) */
static uint32_t vx_bez(const int32_t *p, uint32_t n, int closed, int32_t *o)
{
    uint32_t i, k, e = closed ? n : n - 1u;
    for (i = 0; i < e; i++, o += 6) {
        const int32_t *a = &p[2u * (i ? i - 1u : (closed ? n - 1u : 0u))], *b = &p[2u * i], *c = &p[2u * ((i + 1u) % n)];
        int32_t x0 = (a[0] + b[0]) / 2, y0 = (a[1] + b[1]) / 2, x1 = (b[0] + c[0]) / 2, y1 = (b[1] + c[1]) / 2;
        if (!closed && i == 0u) { x0 = b[0]; y0 = b[1]; }
        if (!closed && i + 1u == e) { x1 = c[0]; y1 = c[1]; }
        if (i == 0u) { o[0] = x0; o[1] = y0; }
        for (k = 1; k <= 3u; k++) {
            int32_t t = (int32_t)k * 85, u = 256 - t;   /* (t / 256: thirds) */
            o[2u * k] = k == 3u ? x1 : (u * u * x0 + 2 * u * t * b[0] + t * t * x1) >> 16;
            o[2u * k + 1u] = k == 3u ? y1 : (u * u * y0 + 2 * u * t * b[1] + t * t * y1) >> 16;
        }
    }
    return e;
}
static void vx_curve(const vxf_t *f, const int32_t *p, uint32_t n, int closed, int32_t h)
{
    int32_t o[2 * 49];                                   /* (16 points closed at most) */
    uint32_t i, e = 3u * vx_bez(p, n, closed, o);
    for (i = 0; i < e; i++)
        vx_line(f, o[2u * i], o[2u * i + 1u], o[2u * i + 2u], o[2u * i + 3u], h);
}
/* an ellipse (Q4 units), n sides, its top at angle a0 .. a1 (16-bit turns) */
static void vx_arc(const vxf_t *f, int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint32_t a0, uint32_t a1, uint32_t n,
                   int32_t h)
{
    uint32_t i;
    int32_t px = 0, py = 0;
    for (i = 0; i <= n; i++) {
        uint32_t a = a0 + (uint32_t)(((uint64_t)(a1 - a0) * i) / n);
        int32_t x = cx + ((rx * og_cos(a)) >> 15), y = cy + ((ry * og_sin(a)) >> 15);
        if (i) vx_line(f, px, py, x, y, h);
        px = x;
        py = y;
    }
}
static uint32_t vx_rnd(uint32_t *r) { *r ^= *r << 13; *r ^= *r >> 17; *r ^= *r << 5; return *r; }
/* the level of track t now (0..256: its part's peak, slewed: a hit at once, a quick fall), k: which drawing; its time
 * runs with it (once a frame) */
static int32_t vx_level(const track_t *t, uint32_t k, int32_t en_home)
{
    uint32_t dt = ui.frame - vxs.fr[k], dm = fm1_ms - vxs.ms[k];
    int32_t v;
    if (!dt)
        return vxs.en[k];
    if (dt > 8u) dt = 8u;
    vxs.fr[k] = ui.frame;
    vxs.ms[k] = fm1_ms;
    if (dm > 100u) dm = 100u;                            /* (a pause: no jump) */
    if (vxs.en[k])                                       /* (0.9.6) the mock-up's time: 30 frames a second while it sounds */
        vxs.mt[k] += dm * 7680u / 1000u;
    if (ui_prefs & PREF_ANIM_OFF)
        return vxs.en[k] = 0;                            /* (ANIM OFF: at rest) */
    if (en_home >= 0)
        v = en_home;                                     /* (HOME: its own, eco_step's) */
    else {
        v = ((track_t *)t)->peak * 256 / 7000;
        ((track_t *)t)->peak = 0;
        v = v > 256 ? 256 : v;
        v = v > vxs.en[k] ? v : vxs.en[k] + (v - vxs.en[k] - 2) / 3;
    }
    v = v > 4 ? v : 0;                                   /* (HOME's level rests a little above 0: silence) */
    vxs.en[k] = v;
    if (v)
        vxs.tm[k] += dt * (uint32_t)(120 + v * 4);
    return v;
}

/* ------------------------------------------------------------------------------------------------- VOICE --- */
/* the articulation (vxs.art): 0 tongue x (front -), 1 its height (palate 19 .. low 32), 2 the tip's lift, 3 the jaw
 * (Q8 of its full opening), 4 lips round, 5 lips closed, 6 velum down, 7 lower lip to the teeth, 8 the constriction's
 * x, 9 its y (Q4 units), 10 how closed it is (0 open .. 256 shut); returns the phoneme's class (PC_VOW without WORDS) */
/* each place of articulation (sing.c PL_LAB .. PL_GLO): the tongue's body -x, y (units; 0: as the vowel), the tip's lift
 * (/ 2), the jaw (0: as the vowel), the lips (1 closed, 2 the lower on the teeth), the constriction's -x, y (units) */
static const uint8_t VH_PL[9][7] = {{0, 0, 0, 40, 1, 40, 30}, {0, 0, 0, 50, 2, 38, 28}, {26, 0, 150, 70, 0, 36, 27},
                                    {0, 0, 128, 60, 0, 31, 22}, {24, 21, 85, 60, 0, 27, 21}, {24, 19, 0, 50, 0, 23, 20},
                                    {12, 19, 0, 60, 0, 12, 21}, {9, 21, 0, 0, 0, 8, 24}, {0, 0, 0, 0, 0, 5, 51}};
static void vx_vowel_xy(int32_t f1, int32_t f2, int32_t *x, int32_t *y)
{
    *x = -11 * 16 - clamp(f2 - 800, 0, 1500) * 15 * 16 / 1500;      /* F2 800 .. 2300 Hz: back .. front */
    *y = 20 * 16 + clamp(f1 - 270, 0, 500) * 11 * 16 / 500;         /* F1 270 .. 770: high .. low */
}
static VX_CODE uint32_t vx_voice_target(const track_t *t, int16_t *a, int32_t *voi, int32_t *asp, int32_t *fri)
{
    int32_t f1, f2, x, y, i;
    uint32_t pl = PL_NONE, cls = PC_VOW, rnd = 0;
    if (t->p[P_VLANG]) {
        const sing_t *s = sing_view(t);
        uint32_t c = sing_phon(s);
        f1 = s->f[0];
        f2 = s->f[1];
        cls = PHON[c].cls;
        pl = PHON[c].place & 0x7Fu;
        rnd = PHON[c].place & PL_RND;
        if (cls == PC_ASP || cls == PC_SIL) pl = PL_NONE;
        *voi = s->gv > 0 ? s->gv >> 7 : 0;
        *asp = s->ga > 0 ? s->ga >> 7 : 0;
        *fri = s->gf > 0 ? s->gf >> 6 : 0;
        if (cls == PC_PLO && s->st == 0u) *fri = 0;
        if (cls == PC_SIL) *voi = 0;
    } else {                                             /* VOWEL -> VOWEL2 over TALK (as formant_render) */
        int32_t v0 = t->p[P_E0], v1 = t->p[P_E1], k = 0, j;
        uint32_t g = 0;
        for (j = 0; j < (int32_t)NVOICE; j++)
            if (t->v[j].active && (uint32_t)(t->v[j].s[7] & FMT_TALK_MASK) > g) g = (uint32_t)t->v[j].s[7] & FMT_TALK_MASK;
        if (t->p[P_E2]) { k = (int32_t)(g >> 9); k = (k * (65536 - k)) >> 15; }
        v0 += ((v1 - v0) * k) >> 15;
        {
            int32_t xx = clamp(v0, 0, 127) * 4 * 256 / 127, ii = xx >> 8, fr = xx & 255;
            if (ii >= 4) { ii = 3; fr = 256; }
            f1 = VOWEL_F[ii][0] + (((VOWEL_F[ii + 1][0] - VOWEL_F[ii][0]) * fr) >> 8);
            f2 = VOWEL_F[ii][1] + (((VOWEL_F[ii + 1][1] - VOWEL_F[ii][1]) * fr) >> 8);
            rnd = v0 > 80;
        }
        *voi = 256 - t->p[P_E5] * t->p[P_E5] / 64;
        *asp = t->p[P_E5] * 2;
        *fri = 0;
    }
    vx_vowel_xy(f1, f2, &x, &y);
    a[0] = (int16_t)x;
    a[1] = (int16_t)y;
    a[2] = 0;
    a[3] = (int16_t)clamp((f1 - 250) * 256 / 520, 0, 256);
    a[4] = (int16_t)(rnd ? 256 : 0);
    a[5] = 0;
    a[6] = (int16_t)(cls == PC_NAS ? 256 : 0);
    a[7] = 0;
    a[8] = (int16_t)(-30 * 16);                          /* (the constriction: the teeth by default) */
    a[9] = (int16_t)(27 * 16);
    a[10] = (int16_t)(pl == PL_NONE ? 0 : cls == PC_PLO || cls == PC_NAS || cls == PC_AFF ? 256 : cls == PC_FRI ? 190 : 110);
    if (pl != PL_NONE && pl <= PL_GLO) {                 /* the place: what touches what (VH_PL) */
        const uint8_t *g = VH_PL[pl - 1u];
        if (g[0]) a[0] = (int16_t)(-g[0] * 16);
        if (g[1]) a[1] = (int16_t)(g[1] * 16);
        a[2] = (int16_t)(g[2] * 2);
        if (g[3]) a[3] = g[3];
        a[5] = (int16_t)((g[4] & 1u) << 8);
        a[7] = (int16_t)((g[4] & 2u) << 7);
        a[8] = (int16_t)(-g[5] * 16);
        a[9] = (int16_t)(g[6] * 16);
    }
    for (i = 0; i < 11; i++)
        a[i] = (int16_t)clamp(a[i], -0x7000, 0x7000);
    return cls;
}
static uint32_t vx_age(const track_t *t, uint32_t k, int32_t *note);
/* the frames of the mock-up's time (30 a second, with the sound) since it last ran: the nod's spring, the head's sway and
 * breath, the glottal pulses up the tract (every 4th while it is voiced; up the nose with m n ng), the waves leaving
 * the mouth (every 6th, the lips open; the nose's with m n ng) */
static VX_CODE void vh_step(int32_t en, int32_t voi)
{
    uint32_t n = (vxs.mt[0] >> 8) - vxs.vmt, j, k;
    vxs.vmt = vxs.mt[0] >> 8;
    if (!en) {                                           /* (silence: nothing on its way, the nod as it lies) */
        memset(vxs.pw, 0, sizeof vxs.pw);
        vxs.vow &= 1u;
        return;
    }
    for (n = n < 4u ? n : 4u; n; n--) {
        vxs.vph += (uint32_t)(120 + en * 4);
        if (vxs.vow & 2u) {
            vxs.nodv -= (1049 * (en > 150 ? en : 150)) >> 8;   /* (~0.03 rad a frame: a damped nod, ~3 degrees) */
            vxs.vow &= 1u;
        }
        vxs.nodv += (-vxs.nod * 23 - vxs.nodv * 49) / 256;     /* (w 0.3, damping 0.32, a frame) */
        vxs.nod += vxs.nodv;
        for (j = 0; j < 2u; j++) {                       /* (the pulses, the waves: each a ring, its slot 4 ago long gone) */
            uint32_t lim = j ? 26u * 16u : 65536u, d = j ? 18u : 4915u + (uint32_t)(2294 * en >> 8);   /* (1.15 units;
                                                          * 0.075 .. 0.11 of the way, a frame) */
            if (vxs.pwk[j] < 255u) vxs.pwk[j]++;
            if (voi > 30 + 10 * (int32_t)j && vxs.pwk[j] >= 4u + 2u * j && (!j || vxs.art[5] <= 160 || vxs.art[6] > 128)) {
                k = vxs.pwi[j]++ & 3u;
                vxs.pw[j][k] = 1;
                vxs.pwn[j] = (uint8_t)(vxs.art[6] > 128 ? vxs.pwn[j] | 1u << k : vxs.pwn[j] & ~(1u << k));
                vxs.pwk[j] = 0;
                if (j) vxs.wh[k] = (uint8_t)(voi < 255 ? voi : 255);
            }
            for (k = 0; k < 4u; k++)
                if (vxs.pw[j][k])
                    vxs.pw[j][k] = (uint16_t)(vxs.pw[j][k] + d < lim ? vxs.pw[j][k] + d : 0u);
        }
    }
}
/* (YELL 1.5.0) the mouth, close, yelling: dusty rose lips round a dark mouth, the upper teeth (the lower ones too, wide
 * open), the tongue red at its floor, blue arcs of sound leaving it at both corners (vh_step's waves, as it is voiced).
 * Its shape is the vowel sounding (vx_voice_target: sing_view's formants with WORDS on, VOWEL / VOWEL2 / TALK without):
 * the jaw (F1) opens it, the tongue forward (F2) widens it, the lips rounded (o u w) narrow and round it, closed (p b m)
 * shut it, the lower lip on the teeth (f v) shows them; A wide and tall, E wide and flat, O round, U small. Still in
 * silence (a little open, as the vowel lies) */
#define VX_ROSE 0xAB0Fu                                  /* the lips (#AA6078) */
static void vx_mouth_row(int32_t cx, int32_t y, int32_t w, uint16_t c)
{
    if (w > 0) cv_rect((cx - w + 8) >> 4, y, ((cx + w + 8) >> 4) - ((cx - w + 8) >> 4) + 1, 1, c);
}
static VX_CODE void vx_voice(const track_t *t, const int32_t *A, int32_t en_home)
{
    int16_t tg[11], *a = vxs.art;
    int32_t en = vx_level(t, 0, en_home), voi, asp, fri, i, o, fr, rd, cl, W, H, lip, base, cx, cy, y, tt, th;
    uint32_t cls = vx_voice_target(t, tg, &voi, &asp, &fri), n0 = vxs.nms[0], k;
    uint16_t rose = yf_c(VX_ROSE), dark = yf_c(ux_mix(T_BG, YF_RED, 14)), tooth = yf_c(T_TEXT), red = yf_c(YF_RED);
    vx_age(t, 0, 0);                                     /* (a note newer than the last: WORDS off, an onset) */
    if (!vxs.init) {
        vxs.init = 1;
        for (i = 0; i < 11; i++) a[i] = tg[i];
        vxs.nod = vxs.nodv = 0;
        memset(vxs.pw, 0, sizeof vxs.pw);
        vxs.pwk[0] = vxs.pwk[1] = 255;
        vxs.vmt = vxs.mt[0] >> 8;
    }
    if (en || t->p[P_VLANG])                             /* (it moves as it sings; still in silence) */
        for (i = 0; i < 11; i++) a[i] = (int16_t)(a[i] + (tg[i] - a[i]) / 2);
    voi = voi * en >> 8;
    (void)asp; (void)fri;
    k = t->p[P_VLANG] ? cls == PC_VOW : 0u;
    if (t->p[P_VLANG] ? k && !(vxs.vow & 1u) : vxs.nms[0] != n0)
        vxs.vow |= 2u;
    vxs.vow = (uint8_t)((vxs.vow & 2u) | k);
    vh_step(en, voi);
    o = clamp(a[3], 0, 256) * (51 + (en * 205 >> 8)) >> 8;   /* how open: the jaw, by the level */
    fr = clamp((-a[0] - 176) * 256 / 240, 0, 256);
    rd = clamp(a[4], 0, 256);
    cl = clamp(a[5], 0, 256);
    base = (A[2] < A[3] ? A[2] : A[3]) * 16 * 40 / 100;
    W = base * (150 + fr * 90 / 256 + o * 60 / 256 - rd * 95 / 256) / 256;
    H = base * (14 + o * 160 / 256 + rd * 40 / 256) / 256 * (256 - cl) / 256;
    lip = base * (22 + rd / 10) / 256;
    cx = (A[0] * 2 + A[2]) * 8;
    cy = (A[1] * 2 + A[3]) * 8;
    vxs.mw = (int16_t)W;
    vxs.mh = (int16_t)H;
    yf_disc(cx, cy, W + lip, H + lip * 4 / 5, -0x7FFFFFFF, 0x7FFFFFFF, rose);
    tt = H * (30 + clamp(a[7], 0, 256) * 30 / 256) / 100;   /* (the upper teeth; f v: the lower lip on them) */
    th = H * 45 / 100;                                   /* (the tongue's height) */
    for (y = (cy - H) >> 4; H > 16 && y <= (cy + H) >> 4; y++) {   /* inside: row by row */
        int32_t dy = y * 16 + 8 - cy, w, tw;
        if (dy * dy >= H * H) continue;
        w = (int32_t)isqrt32((uint32_t)(H * H - dy * dy)) * W / H;
        vx_mouth_row(cx, y, w, dy < -H + tt || (o > 140 && dy > H - H / 6) ? tooth : dark);
        if (dy > H - th && dy < H - (o > 140 ? H / 6 : 0)) {   /* the tongue: an ellipse at the floor */
            int32_t u = dy - (H - th / 2), q = th / 2 > 0 ? th / 2 : 1;
            tw = u * u < q * q ? (int32_t)isqrt32((uint32_t)(q * q - u * u)) * (W * 6 / 10) / q : 0;
            vx_mouth_row(cx, y, tw < w ? tw : w, red);
        }
    }
    if (H > 16 && tt > 24)                               /* the teeth's gaps */
        for (i = -2; i <= 2; i++)
            cv_rect((cx + i * W * 2 / 7 + 8) >> 4, (cy - H + tt / 3 + 8) >> 4, 1, (tt * 2 / 3) >> 4 > 0 ? (tt * 2 / 3) >> 4 : 1, dark);
    if (H <= 16)
        og_line(cx - W, cy, cx + W, cy, dark);
    for (k = 0; k < 4u; k++)                             /* the sound, leaving at both corners */
        if (vxs.pw[1][k]) {
            int32_t R = W + lip + 40 + vxs.pw[1][k] * base / 256 / 3, fade = 100 - vxs.pw[1][k] * 85 / (26 * 16);
            uint16_t c = yf_c(ux_mix(T_BG, T_THEME, clamp(fade, 10, 100)));
            yf_arc(cx, cy, R, R * 3 / 4, YF_DEG(325), YF_DEG(70), 6, c);
            yf_arc(cx, cy, R, R * 3 / 4, YF_DEG(145), YF_DEG(70), 6, c);
        }
}

/* ------------------------------------------------------------------------------------------------ ANIMAL --- */
/* the three animals, the same points in each (units, facing left, ~100 x 70): the outline (16, from the beak / snout
 * / mouthparts' tip round the head, the back, the tail, the belly, the throat, the chin), four limbs (hip knee foot:
 * a bird's two legs, the others folded into its belly; an insect's front, middle and jumping legs; a mammal's four), the
 * wing (5: a bird's folded wing, an insect's forewings, a mammal's ribcage), two head strokes (3: a crest, antennae,
 * ears), the eye, the mouth's corner, the throat's organ (syrinx, tymbal, larynx) */
enum { VA_OUT = 0, VA_LIMB = 32, VA_WING = 56, VA_HEAD = 66, VA_EYE = 78, VA_MTH = 80, VA_ORG = 82, VA_NP = 84 };
static const int8_t VX_AN[3][VA_NP] = {
    {   /* a bird (a songbird perched) */
        -48, -15, -34, -24, -26, -29, -17, -24, -8, -15, 8, -11, 22, -7, 30, -6, 52, 3, 30, 4, 18, 11, 2, 15, -12, 9, -20, -1,
        -26, -8, -38, -12,
        2, 13, 7, 23, 1, 33, 8, 12, 13, 23, 8, 33, 10, 12, 10, 12, 10, 12, 12, 11, 12, 11, 12, 11,
        -15, -12, 4, -14, 30, -3, 12, 4, -8, 2,
        -27, -28, -26, -35, -19, -38, -23, -27, -18, -32, -13, -33,
        -32, -20, -36, -14, -16, 2},
    {   /* an insect (a cricket) */
        -46, 3, -44, -8, -37, -13, -29, -11, -21, -13, 0, -11, 20, -9, 36, -5, 50, 0, 37, 4, 22, 8, 2, 8, -18, 7, -28, 6,
        -35, 7, -43, 7,
        -24, 6, -33, 16, -40, 25, -14, 7, -10, 19, -18, 28, 2, 6, 24, -12, 36, 26, -8, 7, -2, 18, 4, 27,
        -22, -13, 0, -16, 42, -7, 30, -2, -16, -7,
        -43, -9, -32, -36, 8, -46, -41, -9, -22, -32, 24, -38,
        -38, -5, -42, 4, 18, -2},
    {   /* a mammal (a fox) */
        -52, -6, -38, -17, -29, -22, -20, -17, -10, -15, 8, -16, 22, -15, 30, -15, 52, -19, 35, -2, 22, 6, 2, 8, -14, 6, -22, 2,
        -31, -1, -45, -1,
        -14, 4, -17, 18, -15, 32, -8, 4, -9, 18, -6, 32, 18, 4, 26, 17, 20, 32, 23, 4, 31, 17, 26, 32,
        -14, -9, 0, -11, 12, -7, 6, 5, -10, 4,
        -28, -21, -26, -33, -20, -20, -24, -20, -19, -31, -15, -17,
        -36, -13, -38, -3, -27, 2},
};
static const uint8_t VA_EYE_R[3] = {3, 5, 2};
/* MODE -> the animal on the line insect 0 .. bird 128 .. mammal 256; the middle of its presets' SIZE */
static const uint8_t VA_POS[AN_NMODE] = {128, 0, 128, 0, 255}, VA_MID[AN_NMODE] = {64, 30, 50, 70, 64};   /* (.. its presets' SIZE) */
static VX_CODE void vx_animal(const track_t *t, int32_t cx, int32_t cy, int32_t s, int32_t en_home)
{
    vxf_t f = {cx, cy, s};
    const int16_t *p = t->p;
    uint32_t mode = an_mode(p), i, j;
    int32_t en = vx_level(t, 1, en_home), act = 0, w[3], m, tgt, pt[2 * 42], q[2 * 16], op, flap, hb;
    uint32_t tm = vxs.tm[1];
    for (i = 0; i < NVOICE; i++) {                       /* the call now: each voice's level (its syllable's, CMOS's gate) */
        const voice_t *v = &t->v[i];
        int32_t a;
        if (!v->active) continue;
        a = v->env_out > 0 ? v->env_out >> 7 : 0;
        if (mode == AN_WHSTL) a = a * clamp((int32_t)v->ph[1], 0, 24000) / 16000;
        if (a > act) act = a;
    }
    act = clamp(act, 0, 256) * clamp(en * 2, 0, 256) >> 8;
    tgt = VA_POS[mode];
    if (mode != AN_CMOS) {                               /* SIZE (CMOS: CAP there) past the mode's own animals' sizes */
        int32_t d = p[P_E3] - VA_MID[mode];
        d = d > 12 ? d - 12 : d < -12 ? d + 12 : 0;
        tgt += d * 6 / 5;
        if (mode != AN_GLOTT)
            tgt += (og_sin(tm >> 2) * p[P_E2]) >> 17;   /* (CHAOS stirs it) */
    }
    tgt = clamp(tgt, 0, 256);
    m = vxs.w[0];
    if (!vxs.w[1]) { vxs.w[1] = 1; m = tgt; }           /* (the first look: at once) */
    if (vxs.w[2] != (int16_t)ui.frame) {                 /* (the metamorphosis glides: once a frame) */
        m += (tgt - m) / 5 + (tgt > m) - (tgt < m);
        vxs.w[2] = (int16_t)ui.frame;
    }
    vxs.w[0] = (int16_t)m;
    w[0] = m >= 128 ? (256 - m) * 2 : m * 2;             /* bird */
    w[1] = m < 128 ? (128 - m) * 2 : 0;                  /* insect */
    w[2] = m > 128 ? (m - 128) * 2 : 0;                  /* mammal */
    if (w[0] > 256) w[0] = 256;
    hb = act * 60 / 256;
    for (i = 0; i < VA_NP / 2; i++)                      /* the animal now: the three mixed (Q4 units) */
        for (j = 0; j < 2u; j++)
            pt[2 * i + j] = (VX_AN[0][2 * i + j] * w[0] + VX_AN[1][2 * i + j] * w[1] + VX_AN[2][2 * i + j] * w[2]) >> 4;
    /* the call: the beak / mouth opens (the chin down about the mouth's corner), wings, legs, ribs move */
    op = act * (8 + (mode == AN_GLOTT ? p[P_E1] / 16 : 0)) / 256 * 16;
    pt[2 * 15 + 1] += op * (w[0] + w[2]) / 256 + op / 3;
    pt[2 * 14 + 1] += op / 3;
    flap = 0;
    if (mode == AN_PULSE) flap = act ? (int32_t)((ui.frame & 1u) ? 1 : -1) * (2600 + act * 20) : 0;
    else if (mode == AN_WING) flap = act ? og_sin(ui.frame * 0x5100u) * (act * 26) >> 15 : 0;
    else if (act > 40) flap = og_sin(ui.frame * 0x2400u) * (act / 4) >> 9;
    flap -= (w[1] * 3000) >> 8;                           /* (an insect's wings raised a little, as it sings) */
    {   /* the body: three isotherms, the outer cold */
        static const int16_t SC[3] = {256, 170, 96}, HT[3] = {40, 116, 176};
        int32_t breath = w[2] ? ((og_sin(tm >> 1) + 32768) >> 12) * w[2] / 256 : 0;
        for (j = 0; j < 3u; j++) {
            for (i = 0; i < 16u; i++) {
                q[2 * i] = 2 * 16 + (((pt[2 * i] - 2 * 16) * SC[j]) >> 8);
                q[2 * i + 1] = ((pt[2 * i + 1] * (SC[j] + (j ? breath : breath / 2))) >> 8);
            }
            vx_curve(&f, q, 16, 1, HT[j] + hb + en / 8);
        }
    }
    /* the limbs: hip, knee, foot (a bird's feet with toes; an insect's legs shaking as it stridulates) */
    for (i = 0; i < 4u; i++) {
        int32_t *l = &pt[VA_LIMB + 6 * i], jx = 0;
        if (mode == AN_PULSE && act && i == 2u) jx = (ui.frame & 1u) ? 2 * 16 : -2 * 16;
        q[0] = l[0]; q[1] = l[1]; q[2] = l[2] + jx; q[3] = l[3] - jx / 2; q[4] = l[4]; q[5] = l[5];
        if ((q[0] - q[4]) * (q[0] - q[4]) + (q[1] - q[5]) * (q[1] - q[5]) < 4 * 256)
            continue;                                    /* (folded away) */
        vx_line(&f, q[0], q[1], q[2], q[3], i & 1u ? 70 : 120);
        vx_line(&f, q[2], q[3], q[4], q[5], i & 1u ? 70 : 120);
        if (w[2] > 96)                                   /* (a mammal's paws) */
            vx_line(&f, q[4], q[5], q[4] - 4 * 16 * w[2] / 256, q[5], i & 1u ? 70 : 120);
        if (w[0] > 96 && i < 2u) {                       /* (toes) */
            vx_line(&f, q[4], q[5], q[4] - 6 * 16 * w[0] / 256, q[5] + 16, 110);
            vx_line(&f, q[4], q[5], q[4] + 4 * 16 * w[0] / 256, q[5] + 16, 110);
        }
    }
    /* the wing (turned about its root by the flap; WING mode: a blur of two) / the ribcage (breathing) */
    {
        int32_t k, n = mode == AN_WING && act ? 2 : 1, c0 = og_cos((uint32_t)flap & 0xFFFFu), s0 = og_sin((uint32_t)flap & 0xFFFFu);
        for (k = 0; k < n; k++) {
            int32_t ox = pt[VA_WING], oy = pt[VA_WING + 1], cs = k ? c0 : c0, sn = k ? -s0 : s0;
            for (i = 0; i < 5u; i++) {
                int32_t x = pt[VA_WING + 2 * i] - ox, y = pt[VA_WING + 2 * i + 1] - oy;
                int32_t sc = 256 + (w[2] * ((og_sin(tm >> 1) >> 9) + act / 2)) / 256 / 2;
                q[2 * i] = ox + (((x * cs - y * sn) >> 15) * sc >> 8);
                q[2 * i + 1] = oy + (((x * sn + y * cs) >> 15) * sc >> 8);
            }
            vx_curve(&f, q, 5, 1, (k ? 90 : 150) + hb);
            for (i = 1; i < 4u; i++)                     /* (veins / feathers / ribs) */
                vx_line(&f, q[0] + (q[2 * i] - q[0]) / 5, q[1] + (q[2 * i + 1] - q[1]) / 5,
                        q[2 * i] - (q[2 * i] - q[0]) / 6, q[2 * i + 1] - (q[2 * i + 1] - q[1]) / 6, 104 + hb);
        }
    }
    /* the head's strokes: crest, antennae (trembling with the call), ears */
    for (i = 0; i < 2u; i++) {
        int32_t *h = &pt[VA_HEAD + 6 * i], tr = w[1] && act ? (og_sin(ui.frame * 0x3700u + i * 0x5000u) * act) >> 17 : 0;
        q[0] = h[0]; q[1] = h[1]; q[2] = h[2] + tr; q[3] = h[3]; q[4] = h[4] + tr * 2; q[5] = h[5] - tr;
        vx_curve(&f, q, 3, 0, i ? 96 : 140);
    }
    /* the eye (hot), the mouth's line, the throat's organ swelling with the call; song arcs from the mouth */
    vx_arc(&f, pt[VA_EYE], pt[VA_EYE + 1], (VA_EYE_R[0] * w[0] + VA_EYE_R[1] * w[1] + VA_EYE_R[2] * w[2]) >> 4,
           (VA_EYE_R[0] * w[0] + VA_EYE_R[1] * w[1] + VA_EYE_R[2] * w[2]) >> 4, 0, 65536u, 8, 236);
    og_node(cx + ((pt[VA_EYE] * s) >> 8), cy + ((pt[VA_EYE + 1] * s) >> 8), 1, vx_col(250));
    vx_line(&f, pt[VA_MTH], pt[VA_MTH + 1], pt[0], pt[1], 150);
    vx_line(&f, pt[VA_MTH], pt[VA_MTH + 1], pt[2 * 15], pt[2 * 15 + 1], 150);
    {
        int32_t r = (2 * 16 + act * 3 * 16 / 256) * (w[0] + w[2]) / 256;
        if (r > 16)
            vx_arc(&f, pt[VA_ORG], pt[VA_ORG + 1], r, r * 3 / 4, 0, 65536u, 10, 180 + hb);
        if (w[1] > 40)                                   /* (the abdomen's segments: the tymbal pulsing) */
            for (i = 0; i < 4u; i++) {
                int32_t x = (pt[2 * 6] * (int32_t)(i + 1) + pt[2 * 5] * (int32_t)(4 - i)) / 5, sp = act ? (int32_t)((ui.frame + i) & 1u) * 16 : 0;
                vx_line(&f, x + sp, pt[2 * 5 + 1] + 2 * 16, x - 2 * 16 + sp, pt[2 * 11 + 1] - 2 * 16, 60 + (w[1] * (90 + hb) >> 8));
            }
    }
    if (act > 24)                                        /* the call: arcs out of the mouth, as loud as it is */
        for (i = 0; i < 3u; i++) {
            int32_t ph = (int32_t)((tm >> 4) + i * 85u) & 255, r = (6 + ph / 12) * 16;
            vx_arc(&f, pt[0] - 2 * 16, pt[1] + op / 2, r, r, 0x6000u, 0xA000u, 5, (act * (255 - ph)) >> 8);
        }
}

/* ------------------------------------------------------------------------------------------------ DRUM-X --- */
/* the kit as a colony of small beings (units ~124 x 90: x right, y down, the floor at 40), each drum one with eyes and
 * a mouth: the kick large in the middle, the snare flat on its stand, the toms on little legs, the hi-hat two shells,
 * the crash on a long stem, the cowbell a small head over the kick, the clap two little ones clapping */
enum { VK_KICK, VK_SNARE, VK_CLAP, VK_HATC, VK_HATO, VK_TOM, VK_RIM, VK_BELL };
/* 256 * 2^(-ms / half), Q8 (the squash's fall) */
static int32_t vx_fall(uint32_t ms, uint32_t half)
{
    uint32_t n = ms / half;
    int32_t v;
    if (n > 8u) return 0;
    v = 256 >> n;
    return v - (int32_t)((uint32_t)v * (ms % half) / (2u * half));
}
/* a being's outline (ui_being.c bg_outline's, its lobes 3, the spikes' sharpness 4), squashed: at (x, y), radius r
 * (Q4 units), x stretched by ax / 256, then scaled sx sy / 256 about x and its foot (by: y's place after the squash) */
typedef struct { int32_t x, y, by, ax, sx, sy, sp, len, wob, rip, lob, shp; } vxb_t;   /* (0.9.6: lob lobes, shp 4 or 1) */
static void vx_blob(const vxf_t *f, const vxb_t *b, int32_t r, int outer, uint32_t t, uint32_t nv, int32_t h)
{
    uint32_t i, lb = (uint32_t)b->lob;
    int32_t px = 0, py = 0;
    for (i = 0; i <= nv; i++) {
        uint32_t th = (i % nv) * 65536u / nv;
        int32_t rr = r + ((((r * b->wob) >> 8) * ((9175 * og_sin(lb * th + t) + 3932 * og_sin((lb + 2u) * th - 2u * t)) >> 15)) >> 15), x, y;
        if (outer) {
            int32_t c2 = og_sin(((uint32_t)b->sp * th >> 1) + 0x4000u), p = c2 > 0 ? c2 : 0;
            if (b->shp > 1) {
                p = (p * p) >> 15;
                p = (p * p) >> 15;                       /* (c2^4) */
            }
            rr += (((((r * b->len) >> 8) * p) >> 15) * 26) >> 4;
            rr += ((((r * b->rip) >> 8) * og_sin(th * 18u + 3u * t)) >> 15) / 14;
        }
        x = b->x + (((((rr * og_cos(th)) >> 15) * b->ax) >> 8) * b->sx >> 8);
        y = b->by + ((((rr * og_sin(th)) >> 15) * b->sy) >> 8);
        if (i) vx_line(f, px, py, x, y, h);
        px = x;
        py = y;
    }
}
/* a small dot at (x, y) (Q4 units), radius r (Q4 px: under 1.5 px a 2 x 2 dot) */
static void vx_dot(const vxf_t *f, int32_t x, int32_t y, int32_t r, int32_t h)
{
    uint16_t c = vx_col(h);
    int32_t X = f->cx + ((x * f->s) >> 8), Y = f->cy + ((y * f->s) >> 8);
    if (r >= 32) {
        og_node(X, Y, r >> 4, c);
        return;
    }
    X = (X - 8) >> 4;
    Y = (Y - 8) >> 4;
    for (r = 0; r < 4; r++)
        og_plot(X + (r & 1), Y + (r >> 1), c, 256);
}
/* the bichos' face (DRUM-X's beings, the 0.9.6 creatures): two eyes ex either side of x at ey (shut: short lines,
 * else dots of er Q4 px), the mouth at my: a line mw either side, or open (mo) an ellipse mx wide; their heats */
static void vx_face(const vxf_t *f, int32_t x, int32_t ey, int32_t ex, int32_t er, int shut, int32_t my, int32_t mw,
                    int32_t mo, int32_t mx, int32_t he, int32_t hm, int32_t hl)
{
    int32_t k;
    for (k = -1; k <= 1; k += 2) {
        if (shut)
            vx_line(f, x + k * ex - 22, ey, x + k * ex + 22, ey, he);
        else
            vx_dot(f, x + k * ex, ey, er, he);
    }
    if (mo)
        vx_arc(f, x, my + mo / 2, mx, mo, 0, 65536u, 12, hm);
    else
        vx_line(f, x - mw, my, x + mw, my, hl);
}
/* .. as the mock-up's bface: at (x, y) for a body of radius r (Q4 units), m its shout (0..256), shut its eyes; hot
 * warms the mouth (0..256) */
static void vx_bface(const vxf_t *f, int32_t x, int32_t y, int32_t r, int32_t m, int shut, int32_t hot)
{
    int32_t ey = y - r / 10, mo = clamp(m, 0, 256) * r * 42 / 25600, er = ((r * f->s) >> 8) / 10;
    vx_face(f, x, ey, r * 36 / 100, er, shut, mo > 8 ? ey + r * 36 / 100 : ey + r * 34 / 100, r * 14 / 100,
            mo > 8 ? mo : 0, r * 16 / 100 + mo * 22 / 100, 243, 205 + hot / 5, 154);
}
/* a drum's being at (x, y), rx x ry (Q4 units): e its hit now (0..256: the lane's envelope), age since it (ms), t its
 * time (it runs with the sound), sp its spikes, len their length, legs (Q4 units, 0: none); lit 1 the sound edited, -1
 * muted. Struck it squashes (springing back with the hit's age), shuts its eyes and shouts (the mouth open) */
static void vx_bug(const vxf_t *f, int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t e, uint32_t age, uint32_t t,
                   int32_t sp, int32_t len, int32_t legs, int32_t lit)
{
    vxb_t b;
    int32_t sq = e ? (((e * og_cos(age * 229u)) >> 15) * vx_fall(age, 115u)) >> 8 : 0;   /* (22 rad/s, e^-6t) */
    int32_t k, ey, ex, mo, hb = lit > 0 ? 50 : 0, ho = lit < 0 ? -1 : 41 + e * 77 / 256 + hb;
    int32_t hi = lit < 0 ? -1 : 92 + e * 90 / 256 + hb, he = lit < 0 ? -1 : 243;
    uint32_t nv = (uint32_t)clamp(((rx + ry) * f->s >> 12) * 2, 20, 64);
    if (nv < (uint32_t)sp * 3u) nv = (uint32_t)sp * 3u;
    if (sys_load) nv = nv * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);   /* (LITE, ECO) */
    b.x = x;
    b.y = y;
    b.sx = 256 + sq * 90 / 256;
    b.sy = 256 - sq * 102 / 256;
    b.by = y + ry * (256 - b.sy) / 256;
    b.ax = rx * 256 / ry;
    b.sp = sp;
    b.len = len + e * 60 / 256;
    b.wob = 40 + e * 120 / 256;
    b.rip = e * 100 / 256;
    b.lob = 3;
    b.shp = 4;
    if (legs)
        for (k = -1; k <= 1; k += 2) {
            int32_t x1 = x + k * rx * 7 / 10, y1 = y + ry + legs * 6 / 10;
            vx_line(f, x + k * rx / 2, y + ry * 7 / 10, x1, y1, lit < 0 ? -1 : 56 + hb);
            vx_line(f, x1, y1, x + k * rx * 6 / 10, y + ry + legs, lit < 0 ? -1 : 56 + hb);
        }
    vx_blob(f, &b, ry, 1, t, nv, ho);                    /* the membrane (cold), the core */
    vx_blob(f, &b, ry * 66 / 100, 0, t, nv * 2u / 3u, hi);
    ey = b.by - ry * 15 * b.sy / 25600;
    ex = rx * 32 * b.sx / 25600;
    mo = e * ry * 4 / 2560;                              /* the eyes shut on a hard hit; the mouth a shout as loud as it */
    vx_face(f, x, ey, ex, ((ry * 12 / 100 * f->s) >> 12) << 4, e > 90, mo > 6 ? ey + ry * 32 * b.sy / 25600 : ey + ry * 3 / 10,
            ry * 15 / 100, mo > 6 ? mo : 0, ry * 18 / 100 + mo / 5, he, 205, lit < 0 ? -1 : 154);
}
/* the kit at (cx, cy) Q4 px, s: a unit's px (Q8); sel: the sound edited (lit), -1 none */
static void vx_kit(const track_t *t, int32_t cx, int32_t cy, int32_t s, int32_t en_home, int32_t sel)
{
    vxf_t f = {cx, cy, s};
    drum_lane_t *K = drum_kit_of(t);
    int32_t e[8], lt[8], en = vx_level(t, 2, en_home), i, k;
    uint32_t ag[8], now = fm1_ms, dt = now - vxs.kms;
    if (dt > 100u) dt = 100u;                            /* (a pause: no jump) */
    vxs.kms = now;
    vxs.kc = 1;
    for (i = 0; i < 8; i++) {                            /* each lane's hit now: its envelope (velocity, accent, decay) */
        int32_t a = K ? K[i].age : 255;
        lt[i] = dx_lane_muted((uint32_t)i) ? -1 : i == sel;
        e[i] = K && K[i].x.live && lt[i] >= 0 && !(ui_prefs & PREF_ANIM_OFF) ? clamp(K[i].x.ea >> 22, 0, 256) : 0;
        if (K && K[i].dm == 2u) e[i] = e[i] * 2 / 3;   /* (GHOST: a small squash) */
        if (K && a < vxs.age[i] && e[i]) {               /* a new hit (a FLAM's two, a ratchet's each) */
            vxs.hitm[i] = now;
            vxs.last = (uint8_t)i;
        }
        vxs.age[i] = (uint8_t)a;
        ag[i] = now - vxs.hitm[i] < 4000u ? now - vxs.hitm[i] : 4000u;
        if (en || e[i])                                  /* (its time runs with the sound: in silence it rests) */
            vxs.tl[i] += dt * (uint32_t)(60 * 256 + e[i] * 300) * 30u / 256000u;
    }
    vx_line(&f, -60 * 16, 40 * 16, 60 * 16, 40 * 16, 26);   /* the floor */
    /* the crash (BELL) on its stem */
    vx_line(&f, 46 * 16, -24 * 16, 48 * 16, 40 * 16, 41);
    vx_bug(&f, 44 * 16, -30 * 16, 16 * 16, 4 * 16, e[VK_BELL], ag[VK_BELL], vxs.tl[VK_BELL] + 3000u, 9, 40, 0, lt[VK_BELL]);
    /* the hi-hat: two shells on their stand, the top one lifting (OH: its mouth open), together on CH */
    {
        int32_t op = e[VK_HATO] > 5 ? 48 + e[VK_HATO] * 80 / 256 : e[VK_HATC] > 5 ? 0 : 24;
        vx_line(&f, -52 * 16, -2 * 16, -52 * 16, 40 * 16, 41);
        vx_bug(&f, -52 * 16, 0, 12 * 16, 54, e[VK_HATC] * 3 / 5, ag[VK_HATC], vxs.tl[VK_HATC], 12, 10, 0, lt[VK_HATC]);
        vx_bug(&f, -52 * 16, -5 * 16 - op, 12 * 16, 54, e[VK_HATC] > e[VK_HATO] ? e[VK_HATC] : e[VK_HATO],
               ag[VK_HATC] < ag[VK_HATO] ? ag[VK_HATC] : ag[VK_HATO], vxs.tl[VK_HATO] + 900u, 12, 10, 0,
               lt[VK_HATO] < 0 && lt[VK_HATC] < 0 ? -1 : lt[VK_HATO] > 0 || lt[VK_HATC] > 0);
    }
    /* the toms (TOM): two on little legs over the kick, the floor tom on longer ones */
    vx_bug(&f, -15 * 16, -14 * 16, 9 * 16, 7 * 16, e[VK_TOM], ag[VK_TOM], vxs.tl[VK_TOM] + 200u, 5, 20, 6 * 16, lt[VK_TOM]);
    vx_bug(&f, 15 * 16, -14 * 16, 9 * 16, 7 * 16, e[VK_TOM] * 3 / 4, ag[VK_TOM] + 30u, vxs.tl[VK_TOM] + 400u, 5, 20, 6 * 16, lt[VK_TOM]);
    vx_bug(&f, 40 * 16, 18 * 16, 11 * 16, 10 * 16, e[VK_TOM] / 2, ag[VK_TOM] + 60u, vxs.tl[VK_TOM] + 600u, 5, 20, 12 * 16, lt[VK_TOM]);
    /* the kick, large in the middle; the snare flat on its stand */
    vx_bug(&f, 0, 16 * 16, 22 * 16, 20 * 16, e[VK_KICK], ag[VK_KICK], vxs.tl[VK_KICK] + 1000u, 4, 14, 4 * 16, lt[VK_KICK]);
    vx_bug(&f, -34 * 16, 10 * 16, 13 * 16, 6 * 16, e[VK_SNARE], ag[VK_SNARE], vxs.tl[VK_SNARE] + 1400u, 14, 12, 22 * 16, lt[VK_SNARE]);
    /* the rim (RS): a spark on the snare's edge, its rays turning as it rings */
    if (e[VK_RIM] > 5 || lt[VK_RIM] > 0)
        for (k = 0; k < 6; k++) {
            uint32_t a = (uint32_t)k * 10923u + ag[VK_RIM] * 63u;
            int32_t r1 = 3 * 16 + e[VK_RIM] * 4 * 16 / 256;
            vx_line(&f, -47 * 16 + ((32 * og_cos(a)) >> 15), 8 * 16 + ((32 * og_sin(a)) >> 15), -47 * 16 + ((r1 * og_cos(a)) >> 15),
                    8 * 16 + ((r1 * og_sin(a)) >> 15), 154 + e[VK_RIM] * 102 / 256);
        }
    og_node(cx + ((-47 * 16 * s) >> 8), cy + ((8 * 16 * s) >> 8), 1, vx_col(lt[VK_RIM] < 0 ? -1 : 102 + e[VK_RIM] * 154 / 256));
    /* the cowbell (BELL): a small head over the kick */
    vx_bug(&f, 0, -30 * 16, 6 * 16, 5 * 16, e[VK_BELL], ag[VK_BELL], vxs.tl[VK_BELL] + 1800u, 3, 30, 0, lt[VK_BELL]);
    /* the clap: two little ones, apart, clapping together */
    {
        int32_t g = 8 * 16 - e[VK_CLAP] * 6 * 16 / 256;
        vx_bug(&f, -27 * 16 - g, -33 * 16, 4 * 16, 4 * 16, e[VK_CLAP], ag[VK_CLAP], vxs.tl[VK_CLAP] + 2200u, 5, 20, 0, lt[VK_CLAP]);
        vx_bug(&f, -27 * 16 + g, -33 * 16, 4 * 16, 4 * 16, e[VK_CLAP], ag[VK_CLAP], vxs.tl[VK_CLAP] + 2600u, 5, 20, 0, lt[VK_CLAP]);
    }
    /* a FLAM's hit to come: the being's shadow, doubled */
    for (i = 1; i < 8; i++)
        if (K && K[i].fl) {
            static const int8_t PX[8] = {0, -34, -27, -52, -52, -15, -47, 44}, PY[8] = {16, 10, -33, 0, -8, -14, 8, -30};
            vx_arc(&f, PX[i] * 16 + 2 * 16, PY[i] * 16 + 16, 6 * 16, 3 * 16, 0, 65536u, 12, 64);
        }
    vxs.kc = 0;
}

/* ============================================================================ (0.9.6) the mock-up's family === */
/* the mock-up's frame (uFrame): its unit space 124 x 94 fitted in the rectangle A (x y w h px), k / 100 larger, lifted
 * dy (Q4 units) */
static vxf_t vx_uf(const int32_t *A, int32_t k, int32_t dy)
{
    vxf_t f;
    int32_t a = A[2] * 256 / 124, b = A[3] * 256 / 94;
    f.s = (a < b ? a : b) * k / 100;
    f.cx = (A[0] * 2 + A[2]) * 8;
    f.cy = (A[1] * 2 + A[3]) * 8 - ((dy * f.s) >> 8);
    return f;
}
/* the angle (16-bit turns) of t * r radians, t the mock-up's frames (mt, Q8), r = r1000 / 1000 */
static uint32_t vx_ang(uint32_t mt, int32_t r1000)
{
    return mt * (uint32_t)r1000 * 2670u >> 16;          /* (mod 2^32: an angle's 16 bits exact) */
}
static int32_t vx_hash(uint32_t n) { n = (n ^ 61u) ^ (n >> 16); n *= 9u; n ^= n >> 4; n *= 668265261u; return (int32_t)((n ^ (n >> 15)) & 255u); }
/* the squash of a hit (Q8): e (0..256) at age ms (22 rad/s, e^-6t) */
static int32_t vx_sq(int32_t e, uint32_t age)
{
    return (((e * og_cos(age * 229u)) >> 15) * vx_fall(age, 115u)) >> 8;
}
/* ms since track t's newest note (k: which creature saw it; 4000 at most); *note: that note */
static uint32_t vx_age(const track_t *t, uint32_t k, int32_t *note)
{
    uint32_t i, a = 0, n = 60;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].age > a) { a = t->v[i].age; n = t->v[i].note; }
    if (a > vxs.nage[k])
        vxs.nms[k] = fm1_ms;
    vxs.nage[k] = a;
    if (note) *note = (int32_t)n;
    return fm1_ms - vxs.nms[k] < 4000u ? fm1_ms - vxs.nms[k] : 4000u;
}
/* a polyline of n points (Q4 units: x y pairs), closed or not */
static void vx_poly(const vxf_t *f, const int32_t *p, uint32_t n, int closed, int32_t h)
{
    uint32_t i;
    for (i = 1; i < n; i++)
        vx_line(f, p[2u * i - 2u], p[2u * i - 1u], p[2u * i], p[2u * i + 1u], h);
    if (closed)
        vx_line(f, p[2u * n - 2u], p[2u * n - 1u], p[0], p[1], h);
}
/* a line between two points in polar form about c (cx cy, x y scales / 256): angles (16-bit turns), radii (Q4 units) */
static void vx_pl(const vxf_t *f, const int32_t *c, uint32_t a0, int32_t r0, uint32_t a1, int32_t r1, int32_t h)
{
    vx_line(f, c[0] + (((og_cos(a0) * r0) >> 15) * c[2] >> 8), c[1] + (((og_sin(a0) * r0) >> 15) * c[3] >> 8),
            c[0] + (((og_cos(a1) * r1) >> 15) * c[2] >> 8), c[1] + (((og_sin(a1) * r1) >> 15) * c[3] >> 8), h);
}
/* a ring (Q4 units), its sides as many as its size asks */
static void vx_ring(const vxf_t *f, int32_t x, int32_t y, int32_t rx, int32_t ry, int32_t h)
{
    uint32_t n = (uint32_t)clamp(((rx + ry) * f->s) >> 12, 8, 28);
    vx_arc(f, x, y, rx, ry, 0, 65536u, n, h);
}
/* a bicho's body (isoU): its outer outline (the spikes) of radius r, its inner one ri (0: none); g its features (spikes,
 * their length, wobble, ripple, lobes, sharpness, x stretch) and its place (x, by, squashed sx sy about it) */
static void vx_body(const vxf_t *f, const vxb_t *g, int32_t r, int32_t ri, uint32_t t, int32_t ho, int32_t hi, uint32_t no, uint32_t ni)
{
    if (sys_load) {                                      /* (LITE, ECO) */
        no = no * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
        ni = ni * (sys_load == LOAD_ECO ? 1u : 2u) / (sys_load == LOAD_ECO ? 2u : 3u);
    }
    vx_blob(f, g, r, 1, t, no, ho);
    if (ri) vx_blob(f, g, ri, 0, t, ni, hi);
}
/* text s centred on (x, its capitals' top y) Q4 px */
static void vx_text(int32_t x, int32_t y, const char *s, uint16_t c)
{
    cv_text((x >> 4) - text_w(&AF_X, s) / 2, (y >> 4) - AF_X_CAP_Y, &AF_X, s, c);
}

/* (YELL 1.5.0) the head's place in the rectangle A (px): its centre (Q4 px) a little under the middle, its radius,
 * room left for the crest above and the jaw dropping below */
static void vx_hpos(const int32_t *A, int32_t *cx, int32_t *cy, int32_t *r)
{
    *r = A[2] * 24 < A[3] * 28 ? A[2] * 16 * 24 / 100 : A[3] * 16 * 28 / 100;
    *cx = (A[0] * 2 + A[2]) * 8;
    *cy = A[1] * 16 + A[3] * 16 * 57 / 100;
}
/* ------------------------------------------------------------------------------------------- ANALOG --- */
/* 2^(l / 256), Q12 */
static int32_t vx_x2(int32_t l)
{
    int32_t i = l >> 8, f = l & 255, m = 4096 + ((f * (2690 + ((f * 1407) >> 8))) >> 8);
    return i >= 0 ? m << i : i > -31 ? m >> -i : 0;
}
/* a wave of ANALOG's at phase q (16 bit): SAW SQR TRI SIN */
static int32_t vx_anb(uint32_t w, uint32_t q)
{
    q &= 65535u;
    w &= 3u;
    return w == 0u ? 32767 - (int32_t)q : w == 1u ? (q < 32768u ? 32767 : -32767) :
           w == 2u ? (q < 32768u ? (int32_t)q * 2 - 32768 : 98303 - (int32_t)q * 2) : og_sin(q);
}
/* two cycles (64 samples each) of ANALOG's oscillators, noise, the filter (CUT on the note, the envelope opening it a
 * little, RES) and DRIVE (tanh), as the mock-up's anTick: into vxs.wv, normalised (Q12) */
static VX_CODE void vx_an_wave(const track_t *t, int32_t en, uint32_t mt, int32_t note)
{
    const int16_t *p = t->p;
    uint32_t w = (uint32_t)p[P_E0] & 7u, i, rep, r = 4096, rs = (mt >> 8) * 2654435761u + 1u;
    int32_t det = p[P_E1], mix = (p[P_E2] * 516 >> 8), nz = (p[P_E3] * 361 >> 8), mo = clamp(t->mo_cur / 127, 0, 256), k;
    int32_t pos = (int32_t)w * 256 + mo * 3, fr = pos & 255, i0 = pos >> 8, g, a1, a2, a3, ic1 = 0, ic2 = 0, mx = 1, dg;
    int32_t r5 = 256 + det * 2022 / 127 * (256 - mo / 2) / 256 + mo * 3, d3 = det * 218 * (256 + 4 * mo) >> 8;
    uint32_t dr = mt * (uint32_t)det * 2642u >> 16, inc2, wd;
    for (k = p[P_E7]; k > 0; k--) r = (r * 4340u) >> 12;   /* INT: osc 2 semitones away, DETUNE cents */
    for (k = p[P_E7]; k < 0; k++) r = (r * 3866u) >> 12;
    r += r * (uint32_t)det / 1200u;
    inc2 = 1024u * r >> 12;
    wd = (uint32_t)(32768 - (mo * 27525 >> 8) - ((og_sin(vx_ang(mt, 50)) * 3932) >> 15));   /* PWM's width */
    g = vx_x2(-992 - 1536 + ((p[P_E4] * 4851) >> 8) - (note - 69) * 256 / 12 + (en * 82 >> 8));   /* CUT / the note / 64 */
    g = clamp(g, 4, 1843);
    g = (g * 12868) >> 12;                               /* (tan (pi fc)) */
    g = clamp(g + (((((g * g) >> 12) * g) >> 12) / 3), 1, 12288);
    k = 8192 - (p[P_E5] * 16017 >> 8);
    a1 = (4096 * 4096) / (4096 + ((g * (g + k)) >> 12));
    a2 = (g * a1) >> 12;
    a3 = (g * a2) >> 12;
    dg = 256 + (p[P_E6] * 3612 >> 8);
    for (rep = 0; rep < 2u; rep++)                       /* (a cycle for the filter to settle, then the two) */
        for (i = rep ? 0u : 64u; i < 128u; i++) {
            uint32_t P = i * 1024u, q = P & 65535u, q2 = (i * inc2 + dr) & 65535u;
            int32_t s, v1, v2, v3, u;
            if (w < 4u) {
                int32_t x1 = (vx_anb((uint32_t)i0, q) * (256 - fr) + vx_anb((uint32_t)i0 + 1u, q) * fr) >> 8;
                int32_t x2 = (vx_anb((uint32_t)i0, q2) * (256 - fr) + vx_anb((uint32_t)i0 + 1u, q2) * fr) >> 8;
                s = (x1 * (256 - mix / 2) + x2 * (mix / 2)) >> 8;
            } else if (w == 4u)
                s = ((q < wd ? 32767 : -32767) * (256 - mix / 2) + (q2 < wd ? 32767 : -32767) * (mix / 2)) >> 8;
            else if (w == 5u)
                s = (vx_anb(0, q) * (256 - mix) + vx_anb(0, (q * (uint32_t)r5) >> 8) * mix) >> 8;
            else if (w == 6u)
                s = (vx_anb(0, q) * (256 - mix) + ((vx_anb(0, q) * og_sin((P * (uint32_t)r5) >> 8)) >> 15) * mix) >> 8;
            else
                s = (vx_anb(0, P) + vx_anb(0, P + (((P >> 4) * (uint32_t)d3) >> 12) + dr) +
                     vx_anb(0, P - (((P >> 4) * (uint32_t)d3) >> 12) - dr * 13u / 10u)) / 3;
            rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
            s = (s + ((((int32_t)(rs >> 16) - 32768) * nz) >> 7)) >> 3;   /* (NOISE) Q12 */
            v3 = s - ic2;
            v1 = (a1 * ic1 + a2 * v3) >> 12;
            v2 = ic2 + ((a2 * ic1 + a3 * v3) >> 12);
            ic1 = clamp(2 * v1 - ic1, -150000, 150000);
            ic2 = clamp(2 * v2 - ic2, -150000, 150000);
            if (!rep) continue;
            u = clamp(((v2 * dg) >> 8) >> 4, -768, 768);   /* DRIVE: tanh, Q8 */
            u = u * (1769472 + u * u) / (1769472 + 9 * u * u);
            vxs.wv[i] = (int16_t)(u << 4);
            mx = u << 4 > mx ? u << 4 : -(u << 4) > mx ? -(u << 4) : mx;
        }
    if (mx > 205)
        for (i = 0; i < 128u; i++) vxs.wv[i] = (int16_t)(vxs.wv[i] * 4096 / mx);
}
/* (YELL 1.5.0) the head yelling with the level, its crest the wave (two cycles of the oscillators through the filter and
 * DRIVE, vx_an_wave), hotter as DRIVE is up; its eyes shut at a note */
static VX_CODE void vx_analog(const track_t *t, const int32_t *A, int32_t en_home)
{
    int32_t en = vx_level(t, 3, en_home), note, cx, cy, r, dr = t->p[P_E6] * 516 >> 8;
    uint32_t age = vx_age(t, 3, &note), mt = vxs.mt[3];
    vxs.kc = 1;
    vx_an_wave(t, en, mt, note);
    vx_hpos(A, &cx, &cy, &r);
    yf_wcrest(cx, cy, r, vxs.wv, 128, 8, 128, r * 2 / 5, (og_sin(vx_ang(mt, 60)) * en) >> 20, vx_col(120 + (en * 80 >> 8) + (dr * 50 >> 8)));
    yf_head(cx, cy, r, en * 300 >> 8, YC_NONE, vx_col(60 + (en * 150 >> 8)), 0, age < 90u ? YF_SHUT : 0u, 0);
    vxs.kc = 0;
}

/* ---------------------------------------------------------------------------------------------- FM6 --- */
#ifndef VX_FM6_HOOK
#define VX_FM6_HOOK(k, x, y, r) ((void)0)               /* ui_render.c (host tests): each bicho as drawn (its lint) */
#endif
static const uint8_t FM6_CELL[32][6];                    /* (ui_graph.c) */
static void fm6_routes(uint32_t a, uint8_t *m);
static uint32_t fm6_fb_op(uint32_t a);
static uint32_t fm6_car_ops(uint32_t a);
static uint32_t fm6_alg_of(const track_t *t);
static void fop_freq(const uint8_t *op, char *s);
typedef struct {
    const uint8_t *p;                                    /* the patch as it plays (the macros on it) */
    int32_t env[6], amp[6], rat[6], rad[6], x[6], y[6];  /* per operator 1..6: its envelope now, level x envelope (0..256),
                                                          * ratio (Q8), radius, place (Q4 units) */
    uint32_t alg, car, fbo, st[6];                       /* the algorithm, its carriers, the feedback operator; each stage */
    uint8_t m[6];
} vxfm_t;
/* the operators of track t now: the sounding notes' envelopes (the loudest), each one's level, ratio, size, place */
static void vx_fm_ops(const track_t *t, vxfm_t *o)
{
    uint32_t tr = (uint32_t)(t - trk) % NTRK, k, v, hi = 0, top = 0;
    o->p = fm6_eff[tr].ok ? fm6_eff[tr].p : fm6_patch[tr];
    o->alg = fm6_alg_of(t);
    o->car = fm6_car_ops(o->alg);
    o->fbo = fm6_fb_op(o->alg);
    fm6_routes(o->alg, o->m);
    for (k = 0; k < 6u; k++) {
        const uint8_t *op = o->p + (5u - k) * FP_OP;
        int32_t e = 0, ol = op[FP_OL] % 100u, a = ol * 256 / 99, c = op[FP_FC] & 31;
        o->st[k] = 4;
        for (v = 0; v < FM6_POLY; v++) {                 /* (msfa's level: scaleout units 0..127, the stage's L 0..99) */
            const fm6_env_t *n = &fm6_note[tr][v].env[5u - k];
            int32_t s = (((n->level >> 16) - n->outlevel + 4256) / 32 - 28) * 256 / 99;
            if (!fm6_note[tr][v].live || !t->v[v].active) continue;
            if (s > e || o->st[k] == 4u) { o->st[k] = n->ix | (n->down ? 0u : 8u); }
            e = s > e ? s : e;
        }
        o->env[k] = clamp(e, 0, 256);
        o->amp[k] = ol ? (a * ((a * 154 >> 8) + 102) / 256) * o->env[k] / 256 : 0;   /* ((ol / 99) ^ 1.6) x env */
        o->rat[k] = op[FP_MODE] ? 256 : (c ? c * 256 : 128) * (100 + op[FP_FF] % 100u) / 100;
        o->rad[k] = 120 * (141 + 141 * ol / 99) / 256 * (200 + (o->env[k] * 82 >> 8)) / 256;
        hi = (FM6_CELL[o->alg][k] & 7u) > hi ? FM6_CELL[o->alg][k] & 7u : hi;
        top = (uint32_t)(FM6_CELL[o->alg][k] >> 4) > top ? (uint32_t)FM6_CELL[o->alg][k] >> 4 : top;
    }
    for (k = 0; k < 6u; k++) {                           /* (fmPos: columns 26 apart, the carriers on the floor 38) */
        o->x[k] = ((int32_t)(FM6_CELL[o->alg][k] & 7u) * 2 - (int32_t)hi) * 13 * 16;
        o->y[k] = 28 * 16 - (int32_t)(FM6_CELL[o->alg][k] >> 4) * (top >= 3u ? 324 : 352);
    }
}
/* (YELL 1.5.0) operator k's head at (x, y) units, r its size: the cast's haircut (the HOME punks', a short crest), as
 * hot as its level now, its mouth yelling with it (a modulator into its carrier, below); sel: the operator picked (the
 * theme's colour); sh: DETUNE's shimmer, a faint copy to each side (Q4 units) */
static VX_CODE void vx_fm_bicho(const vxf_t *f, const vxfm_t *o, uint32_t k, int32_t x, int32_t y, int32_t r, uint32_t age, uint32_t mt,
                        int sel, int32_t sh)
{
    int32_t a = o->amp[k], car = (int32_t)(o->car >> k & 1u), on = o->p[(5u - k) * FP_OP + FP_OL] % 100u != 0u, d;
    int32_t X = f->cx + ((x * f->s) >> 8), Y = f->cy + ((y * f->s) >> 8), R = ((r * f->s) >> 8) * 55 / 100;
    uint32_t fl = YF_SHORT | (age < 90u && a > 8 ? YF_SHUT : 0u) | ((YF_CAST >> (k * 4u)) & 1u ? YF_WOMAN : 0u);
    uint32_t cr = (YF_CAST >> (k * 4u + 1u)) & 7u, tt = (mt * (uint32_t)(60 + (a * 260 >> 8)) >> 4) + k * 9000u;
    uint16_t c = sel ? T_THEME : vx_col(on ? 61 + (a * 150 >> 8) : 20);
    if (sh) {
        vxs.dal = 154;
        for (d = -1; d <= 1; d += 2)
            yf_head(X + ((d * sh * f->s) >> 8), Y, R, 0, YC_NONE, ux_mix(T_BG, c, 40), 0, YF_SHORT, 0);
        vxs.dal = 0;
    }
    yf_head(X, Y, R, on ? (car ? a * 8 / 5 : a * 6 / 5) : 0, cr, c, on ? YF_HAIR[k] : T_DIM, fl | (on ? 0u : YF_SLEEP), tt);
}
/* the operator's number by its bicho */
static void vx_fm_num(const vxf_t *f, const vxfm_t *o, uint32_t k, int32_t x, int32_t y, int sel)
{
    char n[2] = {(char)('1' + k), 0};
    vx_text(f->cx + ((x * f->s) >> 8), f->cy + ((y * f->s) >> 8) - 64, n,
            sel ? T_THEME : o->p[(5u - k) * FP_OP + FP_OL] % 100u ? T_MID : T_DIM);
}
/* COLONIA: the operators wired as the algorithm, the carriers standing on the output; sel the operator picked (or 6),
 * op2: OPERATOR 2 (its DETUNE a shimmer) */
static VX_CODE void vx_fm6(const track_t *t, const int32_t *A, int32_t en_home, uint32_t sel, int op2)
{
    vxfm_t o;
    vxf_t f = vx_uf(A, 100, 0);
    int32_t en = vx_level(t, 4, en_home), x0 = 9999, x1 = -9999, y0 = 9999, s, l = 9999, r = -9999, k, j, fb;
    uint32_t mt = vxs.mt[4], age = vx_age(t, 4, 0);
    vxs.kc = 1;
    vx_fm_ops(t, &o);
    for (k = 0; k < 6; k++) {
        x0 = o.x[k] < x0 ? o.x[k] : x0; x1 = o.x[k] > x1 ? o.x[k] : x1; y0 = o.y[k] < y0 ? o.y[k] : y0;
        if (o.car >> k & 1u) { l = o.x[k] < l ? o.x[k] : l; r = o.x[k] > r ? o.x[k] : r; }
    }
    x0 -= 16 * 16; x1 += 18 * 16; y0 -= 13 * 16;         /* (fitTo: the colony fills the frame, at most 1.75 x) */
    s = f.s * 124 * 16 / (x1 - x0);
    j = f.s * 94 * 16 / (47 * 16 - y0);
    s = s < j ? s : j;
    s = s < f.s * 7 / 4 ? s : f.s * 7 / 4;
    f.cx -= ((x0 + x1) / 2 * s) >> 8;
    f.cy -= ((y0 + 47 * 16) / 2 * s) >> 8;
    f.s = s;
    l = (l < -160 ? l : -160) - 128;                    /* the output: the floor, an arrow out */
    r = (r > 160 ? r : 160) + 192;
    vx_line(&f, l, 38 * 16, r, 38 * 16, 36 + en / 2);
    vx_line(&f, r - 48, 36 * 16, r, 38 * 16, 77 + en / 2);
    vx_line(&f, r - 48, 40 * 16, r, 38 * 16, 77 + en / 2);
    for (k = 0; k < 6; k++)                              /* the wires: down, across, down; pulses as fast as the ratio */
        for (j = 0; j < 6; j++)
            if (o.m[k] >> j & 1u) {
                int32_t a = o.amp[j], ya = o.y[j] + o.rad[j], yb = o.y[k] - o.rad[k], my = (ya + yb) / 2, q[8];
                q[0] = o.x[j]; q[1] = ya; q[2] = o.x[j]; q[3] = my; q[4] = o.x[k]; q[5] = my; q[6] = o.x[k]; q[7] = yb;
                vx_curve(&f, q, 4, 0, 31 + (a * 154 >> 8));
                if (a > 8) {                             /* (two pulses along it, as fast as the modulator's ratio) */
                    int32_t n, dx = o.x[k] > o.x[j] ? o.x[k] - o.x[j] : o.x[j] - o.x[k], len = (my - ya) + dx + (yb - my);
                    int32_t rr = f.s * 7 >> 8, mr = o.rat[j] < 14 * 256 ? o.rat[j] : 14 * 256;
                    for (n = 0; n < 2; n++) {
                        int32_t d = (int32_t)(((mt * (uint32_t)(256 + mr / 4) * 786u >> 16) + (uint32_t)n * 128u) & 255u) * len / 256;
                        if (d < my - ya) vx_dot(&f, o.x[j], ya + d, rr, 154 + (a * 102 >> 8));
                        else if ((d -= my - ya) < dx) vx_dot(&f, o.x[j] + (o.x[k] > o.x[j] ? d : -d), my, rr, 154 + (a * 102 >> 8));
                        else vx_dot(&f, o.x[k], my + d - dx, rr, 154 + (a * 102 >> 8));
                    }
                }
            }
    for (k = 0; k < 6; k++)                              /* the carriers' legs, on the floor */
        if (o.car >> k & 1u)
            for (j = -1; j <= 1; j += 2)
                vx_line(&f, o.x[k] + (j * o.rad[k] * 115 >> 8), o.y[k] + (o.rad[k] * 179 >> 8), o.x[k] + (j * o.rad[k] * 154 >> 8), 38 * 16,
                        51 + (o.amp[k] * 77 >> 8));
    fb = clamp(o.p[FP_FB] + t->p[P_E1], 0, 7);           /* FB: a curled tail */
    {
        int32_t X = o.x[o.fbo], Y = o.y[o.fbo], rd = o.rad[o.fbo], q[10];
        q[0] = X + (rd * 205 >> 8); q[1] = Y - (rd * 102 >> 8);
        q[2] = X + rd + 48 + fb * 48 / 7; q[3] = Y - rd - 32 - fb * 32 / 7;
        q[4] = X + rd + 96 + fb * 64 / 7; q[5] = Y + ((og_sin(vx_ang(mt, 200)) * fb * 32 / 7) >> 15);
        q[6] = X + rd + 32; q[7] = Y + (rd * 179 >> 8);
        q[8] = X + (rd * 179 >> 8); q[9] = Y + rd / 4;
        vx_curve(&f, q, 5, 0, fb ? 64 + fb * 154 / 7 : 20);
        if (fb) vx_dot(&f, q[4], q[5], f.s >> 5, 154 + fb * 102 / 7);
    }
    for (k = 0; k < 6; k++) {
        const uint8_t *op = o.p + (5u - (uint32_t)k) * FP_OP;
        int32_t sh = op2 && (uint32_t)k == sel ? (op[FP_DET] > 7u ? op[FP_DET] - 7 : 7 - op[FP_DET]) * 8 : 0;
        vx_fm_bicho(&f, &o, (uint32_t)k, o.x[k], o.y[k], o.rad[k], age, mt, (uint32_t)k == sel, sh);
        vx_fm_num(&f, &o, (uint32_t)k, o.x[k] - o.rad[k] - 64, o.y[k] - o.rad[k] + 16, (uint32_t)k == sel);
        VX_FM6_HOOK(k, f.cx + ((o.x[k] * f.s) >> 8), f.cy + ((o.y[k] * f.s) >> 8), (145 * f.s) >> 8);   /* (the largest it gets) */
    }
    vxs.kc = 0;
}
/* OPERATOR / OPERATOR 2: the colony on the whole panel, the operator picked lit; "ALG 05" over it on the left, its
 * frequency on the right ("OP3 x1.50") */
static VX_CODE void vx_fm6_page(const track_t *t, uint32_t sel, int op2)
{
    static const int32_t A[4] = {4, 14, 232, 124};
    const uint8_t *pt = fm6_patch[(t - trk) % NTRK];
    uint32_t alg = fm6_alg_of(t);
    uint32_t hot = ui.hot_t ? (uint32_t)cur_page()->id[ui.hot_col & 3u] : 0u;
    char b[16] = {'A', 'L', 'G', ' ', (char)('0' + (alg + 1u) / 10u), (char)('0' + (alg + 1u) % 10u), 0};
    char fq[16] = {'O', 'P', (char)('1' + sel), ' ', 0};
    cv_oy = 0;
    vx_fm6(t, A, -1, sel, op2);
    if (!t->p[P_E0])
        str_cpy(b + 6, " PAT", 5);
    cv_text(10, 4, &AF_S, b, hot == P_E0 || hot == P_E7 ? T_ACCENT : T_MID);
    fop_freq(pt + (5u - sel) * FP_OP, fq + 4);
    cv_text_r(228, 4, &AF_S, fq, T_TEXT, T_SURF);
}
/* OP ENV: the picked operator's envelope as the patch has it (from L4 to L1 at R1, L2 at R2, L3 at R3, held while the key
 * is down: a dashed line where it is let go, back to L4 at R4; a stage as wide as its rate is slow), the stage KNOB 3 / 4
 * edit in the accent, its bicho riding the curve where the operator is now; "OP3" top left, the stage's R and L right */
static VX_CODE void vx_fm6env(const track_t *t)
{
    static const char *const STG[4] = {"ATK", "DEC", "SUS", "REL"};
    static const int32_t A[4] = {4, 12, 232, 126};
    const uint8_t *op = fop_bytes((uint32_t)(t - trk));
    vxfm_t o;
    vxf_t f = vx_uf(A, 100, 0);
    int32_t x[6], y[6], k, i, en = vx_level(t, 4, -1), px, py, e, a, r, u, sg = fop_stg & 3u;
    uint32_t mt = vxs.mt[4], age = vx_age(t, 4, 0), ko = fop_op % 6u, st;
    char b[24] = {'O', 'P', (char)('1' + ko), 0};
    (void)en;
    cv_oy = 0;
    vxs.kc = 1;
    vx_fm_ops(t, &o);
#define VFY(l) (22 * 16 - (int32_t)(l) * 42 * 16 / 99)
#define VFW(r) ((4 + (99 - (int32_t)(r)) * (99 - (int32_t)(r)) * 44 / 9801) * 112 * 16 / 216)
    x[0] = -56 * 16;
    y[0] = VFY(op[FP_L1 + 3]);
    for (k = 0; k < 3; k++) {
        x[k + 1] = x[k] + VFW(op[FP_R1 + k]);
        y[k + 1] = VFY(op[FP_L1 + k]);
    }
    x[5] = 56 * 16;
    x[4] = x[5] - VFW(op[FP_R1 + 3]);
    y[4] = y[3];
    y[5] = y[0];
    vx_line(&f, -60 * 16, 26 * 16, 60 * 16, 26 * 16, 26);
    for (i = -20 * 16; i < 22 * 16; i += 48)             /* the key let go */
        vx_line(&f, x[4], i, x[4], i + 22, 31);
    for (k = 0; k < 5; k++)                              /* (3: the hold, no stage of its own) */
        for (i = 0; i < 10; i++) {
            int32_t on = k != 3 && (k < 3 ? k : 3) == sg, dx = x[k + 1] - x[k], dy = y[k + 1] - y[k];
            int32_t ya = y[k] + dy * i / 10, d;
            for (d = 0; d <= on * 12; d += 12)
                vx_line(&f, x[k] + dx * i / 10, ya + d, x[k] + dx * (i + 1) / 10, y[k] + dy * (i + 1) / 10 + d,
                        on ? -2 : 38 + ((22 * 16 - ya) * 154 / (42 * 16)));
        }
    k = sg < 3 ? sg + 1 : 5;
    vx_ring(&f, x[k], y[k], 32, 32, -2);
    vx_ring(&f, x[k], y[k], 40, 40, -2);
    e = o.env[ko];                                       /* where the operator is now: on its stage, as far as its level */
    st = o.st[ko];                                       /* came (held: along the hold, 1.5 s across) */
    py = VFY(e * 99 / 256);
    k = (st & 7u) >= 4u ? 5 : st == 3u ? 3 : st < 3u ? (int32_t)st : 4;
    if (k == 3) {
        if (!vxs.fhold) vxs.fhold = fm1_ms | 1u;
        u = clamp((int32_t)(fm1_ms - vxs.fhold) * 256 / 1500, 0, 256);
    } else {
        int32_t l0 = k == 4 ? vxs.frel * 99 / 256 : op[FP_L1 + ((k + 3) & 3)], l1 = op[FP_L1 + (k < 4 ? k : 3)];
        vxs.fhold = 0;
        u = l1 != l0 ? clamp((e * 99 / 256 - l0) * 256 / (l1 - l0), 0, 256) : 256;
    }
    if (k == 5) { k = 4; u = 256; }
    if (k != 4) vxs.frel = (int16_t)e;                   /* (the level its release sets out from) */
    px = x[k] + (x[k + 1] - x[k]) * u / 256;
    a = o.amp[ko];
    r = 64 + (96 * e >> 8);
    {
        int32_t sp = clamp((o.rat[ko] + 128) >> 8, 1, 9);
        uint32_t tt = mt * 90u >> 8;
        vxb_t g = {px, 0, py - r, 256, 256, 256, sp, 12 + (a * 50 >> 8), 40 + (a * 110 >> 8), (a * 80 >> 8), 3, 4};
        vx_body(&f, &g, r, (r * 159 >> 8), tt, -2, 90 + a / 2, 48, 28);
        vx_bface(&f, px, py - r, r, a * 7 / 5, age < 90u, 0);
    }
    k = sg < 3 ? (x[sg] + x[sg + 1]) / 2 : (x[4] + x[5]) / 2;
    k = clamp(k, -49 * 16, 49 * 16);                     /* (the stage's name under it, inside the curve's ends) */
    vx_text(f.cx + ((k * f.s) >> 8),
            f.cy + ((31 * 16 * f.s) >> 8) - 112, STG[sg], T_THEME);
#undef VFY
#undef VFW
    vxs.kc = 0;
    cv_text(10, 4, &AF_S, b, T_MID);
    str_cpy(b, STG[sg], sizeof b);
    str_cpy(b + str_len(b), "  R ", 5);
    fmt_int(b + str_len(b), op[FP_R1 + sg]);
    str_cpy(b + str_len(b), "  L ", 5);
    fmt_int(b + str_len(b), op[FP_L1 + sg]);
    cv_text_r(228, 4, &AF_S, b, T_TEXT, T_SURF);
}

/* -------------------------------------------------------------------------------------------- WHEEL --- */
/* (YELL 1.5.0) a choir of nine heads, a drawbar each (16' .. 1', three rows): each mouth open as far as its bar is out
 * (the digit by it), yelling more as it sounds; PERC's bar lit; the rotor (its real phase, DEPTH) swaying them */
static VX_CODE void vx_wheel(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    const drw_trk_t *T = &drw_t[drw_part(t)];
    vxf_t f = vx_uf(A, 100, 0);
    uint32_t i, pc = (uint32_t)p[P_E4] % 7u, age = vx_age(t, 5, 0);
    int32_t en = vx_level(t, 5, en_home), perc = 0, pk, dep, r = (12 * 16 * f.s) >> 8;
    vxs.kc = 1;
    if (en) { vxs.rph[0] = T->rph[0]; vxs.rph[1] = T->rph[1]; }   /* (the rotors as they turn while it sounds) */
    dep = (clamp(p[P_WRDEP], 0, 127) + 1) * (T->rwet >> 7) >> 7;  /* (0..256: DEPTH, the rotor on) */
    pk = pc ? 3 + (int32_t)((pc - 1u) & 1u) : -1;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && drw_v[drw_part(t)][i].perc > perc) perc = drw_v[drw_part(t)][i].perc;
    perc >>= 7;                                          /* (PERC's envelope, 0..256) */
    for (i = 0; i < 9u; i++) {
        int32_t l = drw_level(p, i), pp = (int32_t)i == pk ? perc : 0, X = ((int32_t)(i % 3u) * 38 - 44) * 16, Y = ((int32_t)(i / 3u) * 30 - 30) * 16;
        int32_t sw = ((og_sin((vxs.rph[1] >> 16) - i * 5734u) * dep) >> 15) * 3 * 16 / 256, m = l * 32 * (128 + en / 2 + pp / 2) / 256;
        int32_t hx = f.cx + (((X + sw) * f.s) >> 8), hy = f.cy + ((Y * f.s) >> 8);
        char d[2] = {(char)('0' + l), 0};
        yf_head(hx, hy, r, m, YC_NONE, vx_col(l ? 51 + l * 12 + (en * 61 >> 8) + (pp * 80 >> 8) : 20), 0,
                (age < 90u && l > 3 ? YF_SHUT : 0u) | (l ? 0u : YF_SLEEP), 0);
        vx_text(hx + r * 3 / 2, hy + r / 2, d, l ? T_MID : T_DIM);
    }
    vxs.kc = 0;
}

/* -------------------------------------------------------------------------------------------- NOISE --- */
/* (YELL 1.5.0) the head with its hair standing on end, static: each strand a random length, new as the sound goes on
 * (still in silence); COLOR smooths them (white: every strand its own .. brown: in waves); LFSR / META the register's
 * bits, a strand each (long a 1); longer and hotter as it is louder */
static VX_CODE void vx_noise(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    int16_t w[32];
    int32_t en = vx_level(t, 6, en_home), md = p[P_E0] & 3, col = p[P_E1] * 516 >> 8, cx, cy, r, i, v = 0;
    uint32_t mt = vxs.mt[6], age = vx_age(t, 6, 0), reg = 0, seed = (mt >> 8) * 131u;
    vxs.kc = 1;
    for (i = 0; md >= NZ_LFSR && i < (int32_t)NVOICE; i++)
        if (t->v[i].active) { reg = t->v[i].ph[1]; break; }
    for (i = 0; i < 32; i++) {
        int32_t z = md >= NZ_LFSR ? (md == NZ_LFSR ? (int32_t)(reg >> (i & 15) & 1u) : vx_hash((uint32_t)i % 16u * 7u + (mt >> 9)) > 128) * 8191 - 4096
                                  : (vx_hash((uint32_t)i * 7u + seed) - 128) * 32;
        v += (z - v) * (256 - col * 7 / 8) >> 8;
        w[i] = (int16_t)v;
    }
    vx_hpos(A, &cx, &cy, &r);
    yf_wcrest(cx, cy, r, w, 32, 1, 102 + (en * 40 >> 8), r * (12 + (en * 30 >> 8)) / 100, 0, vx_col(90 + (en * 140 >> 8)));
    yf_head(cx, cy, r, en * 307 >> 8, YC_NONE, vx_col(60 + (en * 150 >> 8)), 0, age < 90u ? YF_SHUT : 0u, 0);
    vxs.kc = 0;
}

/* -------------------------------------------------------------------------------------------- PHASE --- */
/* the bent phase of PHASE's wave w at dcw (0..65535), as eng_phase.c's pd_wave bends it (the mock-up's pdPhase) */
static uint32_t vx_pd(uint32_t w, uint32_t dcw, uint32_t ph)
{
    uint32_t x, pk;
    switch (w) {
    case 0: x = 32768u + ((dcw * 32767u) >> 16); return ph < x ? ph * 32768u / x : 32768u + (ph - x) * 32767u / (65535u - x);
    case 1:
        x = 32768u - ((dcw * 31120u) >> 16);
        return ph < x ? ph * 32768u / x : ph < 32768u ? 32768u : ph < 32768u + x ? 32768u + (ph - 32768u) * 32767u / x : 65535u;
    case 2: x = 65535u - ((dcw * 63487u) >> 16); return ph < x ? ph * 65535u / x : 65535u;
    case 3: x = 65535u - ((dcw * 49151u) >> 16); return ph < x ? ph * 65535u / x : (ph - x) * 65535u / (65535u - x);
    case 4:
        x = 65535u - ((dcw * 32767u) >> 16);
        pk = (x * (32768u + ((dcw * 29491u) >> 16))) >> 16;
        pk = pk ? pk : 1u;
        return ph >= x ? 65535u : ph < pk ? ph * 32768u / pk : 32768u + (ph - pk) * 32767u / (x - pk);
    default: return (ph + ((ph * ((dcw * 44000u) >> 16)) >> 16) * 7u) & 65535u;
    }
}
/* .. its sample (Q15): -cos of the bent phase; RSAW RTRI RTRP windowed */
static int32_t vx_pdw(uint32_t w, uint32_t dcw, uint32_t ph)
{
    int32_t c = -og_cos(vx_pd(w, dcw, ph)), win;
    if (w < 5u) return c;
    win = w == 5u ? 65535 - (int32_t)ph : w == 6u ? (ph < 32768u ? (int32_t)ph * 2 : (65535 - (int32_t)ph) * 2) :
          (ph < 16384u ? (int32_t)ph * 4 : ph > 49152u ? (65535 - (int32_t)ph) * 4 : 65535);
    return (c * (win > 65535 ? 65535 : win)) >> 16;
}
/* (YELL 1.5.0) the head, its crest the bent wave (two cycles out: WAVE then WAVE2, FB, the second line, SUB), the strands
 * bending over as DCW is up (the phase bent), swaying with the sound; its eyes shut at a note */
static VX_CODE void vx_phase(const track_t *t, const int32_t *A, int32_t en_home)
{
    const int16_t *p = t->p;
    int32_t en = vx_level(t, 7, en_home), i, mx = 1, prev = 0, cx, cy, r;
    uint32_t mt = vxs.mt[7], age = vx_age(t, 7, 0), w1 = (uint32_t)p[P_E0] & 7u, w2 = p[P_E1] ? (uint32_t)(p[P_E1] - 1) & 7u : w1;
    int32_t fb = (p[P_E7] * 516 >> 8), sub = (p[P_E6] * 516 >> 8), det = p[P_E4], ring = p[P_E5], line2 = det || ring;
    int32_t dcw = clamp((p[P_E2] * 516 >> 8) + en * p[P_E3] * 179 / 127 / 256 - (p[P_E3] * 77 >> 8), 0, 255) * 256;
    uint32_t dr = mt * (uint32_t)det * 6606u >> 16;
    vxs.kc = 1;
    for (i = 0; i < 128; i++) {                          /* two cycles out: WAVE then WAVE2, FB, the second line, SUB */
        uint32_t w = i >= 64 ? w2 : w1, ph = ((uint32_t)(i & 63) * 1024u + (uint32_t)((prev * fb >> 9)) + 65536u) & 65535u;
        int32_t s = vx_pdw(w, (uint32_t)dcw, ph);
        prev = s;
        if (line2) {
            int32_t s2 = vx_pdw(w, (uint32_t)dcw, ((uint32_t)i * 1024u * (3000u + (uint32_t)det) / 3000u + dr) & 65535u);
            s = ring ? (s * s2) >> 15 : (s + s2) / 2;
        }
        s += (((og_sin((uint32_t)i * 512u) * sub) >> 8) * 154) >> 8;
        vxs.wv[i] = (int16_t)clamp(s >> 3, -32000, 32000);
        mx = s >> 3 > mx ? s >> 3 : -(s >> 3) > mx ? -(s >> 3) : mx;
    }
    if (mx > 205)
        for (i = 0; i < 128; i++) vxs.wv[i] = (int16_t)(vxs.wv[i] * 4096 / mx);
    vx_hpos(A, &cx, &cy, &r);
    yf_wcrest(cx, cy, r, vxs.wv, 128, 8, 128, r * 2 / 5, dcw * 50 / 65280 + ((og_sin(vx_ang(mt, 60)) * en) >> 20),
              vx_col(120 + (en * 80 >> 8) + (dcw >> 11)));
    yf_head(cx, cy, r, en * 300 >> 8, YC_NONE, vx_col(60 + (en * 150 >> 8)), 0, age < 100u ? YF_SHUT : 0u, 0);
    vxs.kc = 0;
}

/* --------------------------------------------------------------------------------------------- LOFI --- */
/* (YELL 1.5.0) an 8-bit head, drawn in cells: CHIP sets how coarse (8BIT / FULL fine .. 1BIT chunky; 4BIT, STEP, 4B/2
 * between), gliding there (~0.6 s: vxs.lm); its mouth a box opening with the level (the tongue in it), its eyes a cell
 * (shut at a note); its crest a row of pixel columns, one a knob (ALGO / DUTY, VAR, VIB, BEND, LOOP / MASK, CUT, RES,
 * HP, FILTER's type, DIST, MORPH, MOTION) as tall and hot as it is turned, the byte's bits glowing at their feet
 * (BYTE: the sample held; else the output's level), new each frame or held 1..6 frames (CRUSH, GRIT: the stutter) */
static VX_CODE void vx_lofi(const track_t *t, const int32_t *A, int32_t en_home)
{
    static const uint8_t KN[12] = {P_E2, P_E3, P_E5, P_E6, P_E7, P_FCUT, P_FRES, P_HCUT, P_FTYPE, P_DIST, P_MORPH, P_E4};
    const int16_t *p = t->p;
    uint32_t gap = ui.frame - vxs.fr[8], dm = fm1_ms - vxs.ms[8], new_fr = gap != 0u, w0 = scope_w - 256u, byte, age;
    int32_t en = vx_level(t, 8, en_home), chip = p[P_E0], w = p[P_E1], m, i, j, pk = 6000, hold, cx, cy, r, c, n, gx, gy, op;
    int32_t B = w == RW_BYTE, BF = B || w == RW_FLOAT, cg = (!BF && chip != CHIP_STEP ? p[P_E3] : 0) + (B ? p[P_E5] : 0);
    uint16_t ink, red;
    age = vx_age(t, 8, 0);
    vxs.kc = 1;
    m = chip == CHIP_8BIT ? 0 : chip == CHIP_1BIT ? 256 : chip == CHIP_4B2 ? 179 : chip == CHIP_STEP ? 115 : 102;
    if (gap > 8u || vxs.lm < 0 || (ui_prefs & PREF_ANIM_OFF))
        vxs.lm = (int16_t)m;                             /* (just shown, unset, or at rest: there at once) */
    else if (new_fr) {
        j = (m - vxs.lm) * (int32_t)(dm < 100u ? dm : 100u) / 256;
        vxs.lm = (int16_t)(vxs.lm + (j ? j : (m > vxs.lm) - (m < vxs.lm)));
    }
    hold = 1 + (cg * 5 + 63) / 127;
    if (new_fr && (hold == 1 || !en || gap > 8u || (uint8_t)((vxs.mt[8] >> 8) - vxs.lst) >= (uint32_t)hold)) {
        for (i = 0; i < 256; i++) {                      /* (the last 256 samples out: their peak) */
            int32_t v = scope_buf[(w0 + (uint32_t)i) & (SCOPE_N - 1u)];
            v = v < 0 ? -v : v;
            pk = v > pk ? v : pk;
        }
        byte = (uint32_t)(((scope_buf[(w0 + 255u) & (SCOPE_N - 1u)] * ((4096 << 15) / pk)) >> 15) / 32 + 128) & 255u;
        for (i = 0, j = 0; i < (int32_t)NVOICE; i++)
            if (B && t->v[i].active && t->v[i].age >= (uint32_t)j) { j = (int32_t)t->v[i].age; byte = (uint32_t)((t->v[i].s[0] + 32640) >> 8) & 255u; }
        for (i = 0; i < 8; i++)                          /* (its bits slewed) */
            vxs.bd[i] = (int16_t)(vxs.bd[i] + (((byte >> i & 1u) ? en : 0) - vxs.bd[i]) * 141 / 256);
        vxs.lst = (uint8_t)(vxs.mt[8] >> 8);
    }
    vx_hpos(A, &cx, &cy, &r);
    c = 3 + vxs.lm * 3 / 256;                            /* a cell, px */
    n = (r >> 4) / c;                                    /* the head's radius, cells */
    cx = (cx >> 4) - c / 2;
    cy = (cy >> 4) - c / 2;
    op = en * 300 >> 8;                                  /* (the mouth: 0 .. 300) */
    ink = ux_mix(vx_col(60 + (en * 150 >> 8)), yf_c(T_TEXT), vxs.lm * 60 / 256);   /* (paler as it turns to 1 bit) */
    red = yf_bw() ? T_MID : YF_RED;
    for (gy = -n; gy <= n + n / 2; gy++)                 /* the skull, the jaw dropping as it opens, the ears */
        for (gx = -n - 1; gx <= n + 1; gx++) {
            int32_t ys = gy > 0 ? gy * 256 / (256 + op * 90 / 256) : gy, d = gx * gx + ys * ys;
            if ((d <= n * n && d > (n - 1) * (n - 1)) || ((gx == -n - 1 || gx == n + 1) && (gy == 0 || gy == 1)))
                cv_rect(cx + gx * c, cy + gy * c, c, c, ink);
        }
    for (j = -1; j <= 1; j += 2)                         /* the eyes */
        cv_rect(cx + j * (n * 38 / 100) * c - (age < 177u ? c / 2 : 0), cy - (n / 8) * c, age < 177u ? c * 2 : c, age < 177u ? (c + 1) / 2 : c,
                ink);
    {   /* the mouth: a line shut, a box open (the tongue at its floor) */
        int32_t mw = n * (25 + op * 15 / 300) / 100, mh = op * n / 600, my = cy + (n * 55 / 100) * c;
        if (mh < 1)
            cv_rect(cx - mw * c, my, (2 * mw + 1) * c, c, ink);
        else {
            for (gy = 0; gy <= mh + 1; gy++)
                for (gx = -mw; gx <= mw; gx++)
                    if (gy == 0 || gy == mh + 1 || gx == -mw || gx == mw)
                        cv_rect(cx + gx * c, my + gy * c, c, c, ink);
                    else if (gy == mh && gx > -mw / 2 - 1 && gx < mw / 2 + 1)
                        cv_rect(cx + gx * c, my + gy * c, c, c, red);
        }
    }
    for (i = 0; i < 12; i++) {                           /* the crest: a column a knob, the byte's bits at their feet */
        int32_t x = (i - 6) * (2 * n - 2) / 12, v = clamp(p[KN[i]], 0, 127), top, h;
        top = -(int32_t)isqrt32((uint32_t)(n * n - x * x > 0 ? n * n - x * x : 0)) - 1;
        h = 1 + (KN[i] == P_FTYPE ? v * 2 : (v * 6 + 126) / 127) + (vxs.bd[i & 7] * 2 >> 8);
        cv_rect(cx + x * c, cy + (top - h + 1) * c, c, h * c, vx_col(40 + v * 150 / 127 + en / 4));
        if (vxs.bd[i & 7] > 64)
            cv_rect(cx + x * c, cy + top * c, c, c, vx_col(230));
    }
    vxs.kc = 0;
}

#if FELUCCA_HOST_POWER
#include "ui_smpvis.c"           /* (ports/) SAMPLE's and GRAIN's picture */
#endif
/* ------------------------------------------------------------------------------------------------ the glue --- */
/* the engine's own creature in the rectangle x y w h (px: EDIT's left panel 8 14 108 112, HOME's middle 146 x 112, or a
 * whole panel: each fits itself to it), en_home: HOME's level for the track (-1: its own); 0 when the engine has none
 * (its being then) */
static int32_t vx_fit(int32_t w, int32_t h, int32_t uw, int32_t uh)   /* a unit's px (Q8): uw x uh units in w x h px */
{
    return w * 256 / uw < h * 256 / uh ? w * 256 / uw : h * 256 / uh;
}
static int vx_draw(const track_t *t, int32_t x, int32_t y, int32_t w, int32_t h, int32_t en_home)
{
    const engine_t *e = trk_engp(t);
    int32_t A[4] = {x, y, w, h}, cx = x * 16 + w * 8, cy = y * 16 + h * 8, s;
    if (e == &ENG_FORMANT)                               /* (YELL 1.5.0: the mouth) */
        vx_voice(t, A, en_home);
    else if (trk_eng(t) == ENGI_DRUM) {    /* (the kit ~128 x 92) */
        s = vx_fit(w, h, 128, 92);
        vx_kit(t, cx - (s >> 4), cy + (48 * s >> 8), s, en_home, -1);
    } else if (e == &ENG_ANIMAL)                        /* (the animal ~103 x 78) */
        vx_animal(t, cx, cy, vx_fit(w, h, 103, 78), en_home);
    else if (e == &ENG_ANALOG)
        vx_analog(t, A, en_home);
    else if (trk_eng(t) == ENGI_FM6)
        vx_fm6(t, A, en_home, 6u, 0);
    else if (e == &ENG_WHEEL)
        vx_wheel(t, A, en_home);
    else if (e == &ENG_NOISE)
        vx_noise(t, A, en_home);
    else if (e == &ENG_PHASE)
        vx_phase(t, A, en_home);
    else if (e == &ENG_LOFI)
        vx_lofi(t, A, en_home);
#if FELUCCA_HOST_POWER
    else if (e == &ENG_SAMPLE || e == &ENG_GRAIN)       /* (ports/) the slot's waveform, its region, the playheads */
        vx_smp(t, A);
#endif
    else
        return 0;
    return 1;
}
/* EDIT > KIT (lane -1) and SOUND 1..4 (a DRUM track): the kit large on the panel, KIT over it on the left; on the right
 * the sound last struck (KIT) or the sound edited, lit (SOUND: lane) */
static void vx_kit_page(const track_t *t, int32_t lane)
{
    char b[16];
    uint32_t l;
    vx_kit(t, 120 * 16, 73 * 16, 368, -1, lane);
    l = lane < 0 ? vxs.last & 7u : (uint32_t)lane & 7u;
    str_cpy(b, drum_lane_abbr(t, l), sizeof b);
    str_cpy(b + str_len(b), " \xB7 ", sizeof b - str_len(b));
    str_cpy(b + str_len(b), drum_lane_name(t, l), sizeof b - str_len(b));
    cv_text(8, 6 - AF_X_CAP_Y, &AF_X, "KIT", T_THEME);
    cv_text_r(232, 6 - AF_X_CAP_Y, &AF_X, b, lane < 0 ? T_TEXT : T_THEME, T_SURF);
}

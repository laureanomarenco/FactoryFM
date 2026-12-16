/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (0.6.91) the song generator, second version: HOME + SELECT opens GEN, a screen of three pages (GENRE SEED
 * ENERGY FORM; DRUMS BASS CHORDS ARP; LEAD COMPLEX SWING HUMAN), OCT+ makes the piece, HOME (or OCT-) is done. Included by
 * ui_input.c after song_dice.c (whose helpers it shares: the roles, dhold, euclid, dname_has, dlevel ..).
 *
 * The piece is deterministic: a seed and the knobs make the same piece every time (the same settings and OCT+ again
 * throw a new seed). Each part (drums, bass, chords, arp, lead, sounds, form) draws from its own stream, so turning
 * one part's knob leaves the others as they were. What the tables know (gen_tables.c): the genre's tempo, modes and
 * progressions, its drums as a map of priorities (a hit where the level clears the density: ghosts go first, anchors
 * last), its bass as one of ~50 archetypes written against the kick, its sounds as recipes a role, its kit, HUMAN by
 * how human the genre is, the snare laid back where the genre does. FORM: a loop, parts (A B A C in ARRANGE, as
 * 0.6.81), or a club song (intro, build with a filter opening and a roll, drop, break). UNDO (GLO + G4) brings back
 * what was there.
 * (0.8.3) Composed, not thrown: the key a mode of seven written to the SCALE page (QUANT SNAP) and the chord track's
 * CHORD page set to the piece's chords, so the keys play along in key; the harmony a plan of chords over the loop
 * (gplan: the genre's progression as degrees of the mode, a mode that would turn a chord diminished taking another;
 * the minor key's dominant raised at its cadence, jazz's turnaround, secondary dominants and mixture where the genre
 * colours, each a chord's alterations off the mode); every part reads the plan: the bass the chord's root at each change
 * and its own third, fifth, seventh, approaches that resolve; the chords voiced voice by voice (gvoice: common tones
 * held, the least motion, close, spread or rootless by the genre, no mud below G3); the arp the voiced chord; the lead
 * composed (gen_lead: a motif developed by a phrase template, chord tones on the beats, steps, a leap turned back, a
 * cadence on a stable degree, the borrowed chords' tones followed). The sections relate: B on the predominant, the pop
 * genres' last section a whole step up (a real modulation, its SCALE page stored with it). Every pitched note is in the
 * key but the rules' chromaticism (tests/gen_test.c measures it).
 * (0.8.6) GENRE's first choice, and where the screen always opens: EXPLORE, no genre, every rule broken (gx_genre).
 * (FACTORY) The GEN screen (HOME's GEN 1..3, HOME + SELECT) and the whole piece it made (the sounds, the kits, the mix,
 * the form, EXPLORE's budget) are removed, to make room in the flash: what is left is the core SEQ + SELECT dices a
 * track's sequence with (dice_seq: the genres, the harmony, each role's part). */

#include "gen_tables.c"

/* ------------------------------------------------------------------------------------------- the settings --- */
static struct {
    uint8_t genre;                                      /* 0 RANDOM, 1 + the genre, (0.8.6) GEN_EXPLORE */
    uint16_t seed;                                      /* 0..9999 */
    uint8_t energy, form;                               /* 0..100; 0 LOOP, 1 PARTS, 2 SONG */
    uint8_t amt[GP_N];                                  /* 0 OFF .. 100, GA_AUTO the genre's */
    uint8_t complex, swing, human;                      /* 0..100 (swing: GA_AUTO the genre's) */
    uint8_t page, hot;                                  /* the GEN screen's page, its last knob */
    uint32_t sig;                                       /* the settings of the last piece made (OCT+ again: a new seed) */
    char last[20];                                      /* the last piece: "HOUSE 0421" */
} gp = {GEN_EXPLORE, 1, 50, 1, {GA_AUTO, GA_AUTO, GA_AUTO, GA_AUTO, GA_AUTO}, 50, GA_AUTO, 30, 0, 0, 0, ""};

/* the generator's own random numbers: a stream a part, from the seed */
static uint32_t gq = 1;
static uint32_t gr(void) { gq ^= gq << 13; gq ^= gq >> 17; gq ^= gq << 5; return gq; }
static uint32_t gseed_mix(uint32_t part);
static void gseed(uint32_t part)
{
    gq = ((uint32_t)gp.seed + 1u) * 2654435761u ^ (part + 1u) * 0x9E3779B9u ^ 0x6D2B79F5u ^
         gseed_mix(part);                               /* (0.8.3: a genre's own motifs, figures and drums) */
    if (!gq) gq = 1;
    gr(); gr(); gr();
}
static int32_t grr(int32_t lo, int32_t hi) { return hi <= lo ? lo : lo + (int32_t)(gr() % (uint32_t)(hi - lo + 1)); }
static int gch(uint32_t pct) { return gr() % 100u < pct; }
static uint32_t gpickw(const uint8_t *w, uint32_t n)    /* an index by its weight */
{
    uint32_t i, s = 0, r;
    for (i = 0; i < n; i++) s += w[i];
    if (!s) return 0;
    r = gr() % s;
    for (i = 0; i < n; i++) { if (r < w[i]) return i; r -= w[i]; }
    return n - 1u;
}
enum { GS_PICK, GS_DRUMS, GS_BASS, GS_CHORDS, GS_ARP, GS_LEAD, GS_SOUND, GS_FORM, GS_MIX, GS_TEX, GS_PLAN };

/* ------------------------------------------------------------------------------------------------ the piece --- */
/* (0.8.3) a chord of the plan: its first step, its steps, its root's degree in the mode, its quality (QSTACK) and how
 * its root, third, fifth and seventh move off the mode (bit pairs 0 2 4 6: 1 a semitone up, 2 down; 0 the mode's) */
typedef struct { uint8_t at, len, deg, q, alt; } gch_t;
#define GCH_N 8u
static struct {
    const ggenre_t *g;
    uint32_t gi;
    int16_t root, scale;                                /* the key, as the SCALE page has it (always a mode of seven) */
    uint8_t sc[7];                                      /* (0.8.3) the mode: its degrees' semitones over the tonic */
    uint8_t pal, hx;                                    /* the lead's degrees (bit d: degree d of the mode), the harmony */
    uint8_t pdeg[4], pq[4], pn;                         /* the progression as chosen: degrees, qualities with their colour */
    gch_t ch[GCH_N]; uint8_t nch;                       /* the plan: the chords over the loop */
    uint32_t len, cst;                                  /* the loop, a chord's steps */
    uint32_t amt[GP_N], energy, complex, human, swing;
    uint64_t kick, snare;                               /* the kick's steps, the snare's (bit i; the bass reads them) */
    int32_t vo[4]; uint32_t nvo;                        /* the chord track's last voicing */
    int32_t avo[4]; uint32_t navo;                      /* the arp's */
    uint32_t fm6, ba, vm;
    uint8_t role[NTRK], act[RL_N], trk_of[RL_N];
    uint32_t drum_fill;                                 /* the fill forced (a BUILD section) */
    uint8_t mutant;                                     /* (0.6.95) RANDOM: a hybrid of two or three genres */
    uint16_t snd[NTRK]; uint8_t nsnd;                   /* (0.9.17) the piece's sounds so far (engine << 8 | preset) */
} gs;
#define GKICK(i) ((uint32_t)(gs.kick >> ((i) & 63u)) & 1u)
static uint32_t gseed_mix(uint32_t part) { return part == GS_PICK ? 0u : (gs.gi + 1u) * 0x85EBCA6Bu; }
static ggenre_t gmut;                                   /* (0.6.95) the genre as this throw plays it (its neighbours' parts) */

static void gclear(step_t *s) { memset(s, 0, sizeof *s); s->time = ST_REST; }
/* (0.8.6) EXPLORE: on (this piece is EXPLORE's), dirty (an EXPLORE piece set DIV and PLAYHEADS, which a genre's piece
 * puts back), the engine gen_sound takes (-1: the recipe's), ANIMAL and VOICE tracks so far (two each at most, as FM6);
 * (0.9.13) w: how wild (the COMPLEX knob: 100 every rule broken, as 0.8.6 .. 0.9.12), nmax: a chord's notes at most
 * (the CPU budget), np: the tracks so far in a loop or DIV of their own */
static struct { uint8_t on, dirty, nan, nvo; int8_t eng; uint8_t w, nmax, np; } gx = {0, 0, 0, 0, -1, 100, 4, 0};
static int gxw(uint32_t pct) { return gch(pct * gx.w / 100u); }   /* (0.9.13) EXPLORE: a chance, as wild as COMPLEX */

static void gnote(step_t *s, const int32_t *n, uint32_t cnt, int32_t vel, uint32_t flags)
{
    uint32_t j;
    int32_t top = 0;
    if (gx.on && cnt > gx.nmax) cnt = gx.nmax;          /* (0.9.13) EXPLORE's CPU budget: the top notes left out */
    s->n = (uint8_t)cnt;
    for (j = 0; j < 4u; j++) {
        s->note[j] = (uint8_t)(j < cnt ? clamp(n[j], 0, 127) : 0);
        if (j < cnt && n[j] > top) top = n[j];
    }
    s->time = ST_NOTE;
    s->flags = (uint8_t)(flags | (s->flags & SF_MFINE));   /* (0.9.1: MICRO's 64ths stay with its sixteenth) */
    if (top > 74) vel -= (top - 74) * 2 < 30 ? (top - 74) * 2 : 30;   /* (high notes measured: softer) */
    s->vel = (uint8_t)clamp(vel, 30, 127);
}

/* ---------------------------------------------------------------------------------- (0.8.3) the harmony --- */
/* the mode's degree d (any integer: 7 the octave) from the tonic at or above lo; its pitch class */
static int32_t gnd(int32_t lo, int32_t d)
{
    int32_t o = d >= 0 ? d / 7 : -((6 - d) / 7);
    return lo + ((gs.root - lo) % 12 + 12) % 12 + 12 * o + gs.sc[d - 7 * o];
}
static uint32_t gpc(int32_t d) { return (uint32_t)(gs.root + gs.sc[((d % 7) + 7) % 7]) % 12u; }
static int gminor(void) { return gs.sc[2] == 3u; }      /* the mode's third minor */
static int gin_mode(int32_t n)
{
    uint32_t pc = (uint32_t)(n - gs.root + 120) % 12u, d;
    for (d = 0; d < 7u; d++) if (gs.sc[d] == pc) return 1;
    return 0;
}
/* a chord's stack step s (0 its root, 2 its third, 4 its fifth ..) as a note from the tonic at or above lo, coloured */
static int32_t galt(const gch_t *c, int32_t s)
{
    uint32_t k = (uint32_t)(((s % 7) + 7) % 7), a;
    if (k & 1u) return 0;                               /* (its 2nd, 4th, 6th: the mode's) */
    a = (c->alt >> k) & 3u;
    return a == 1u ? 1 : a == 2u ? -1 : 0;
}
static int32_t gtone(const gch_t *c, int32_t s, int32_t lo) { return gnd(lo, c->deg + s) + galt(c, s); }
static int32_t giv(const gch_t *c, int32_t s) { return gtone(c, s, 12) - gtone(c, 0, 12); }   /* over its root */
/* its pitch classes as a line takes them: the stack, the root and the fifth, the third (not a suspension's) */
static uint32_t gpcm(const gch_t *c)
{
    uint32_t m = 0, j, q = c->q;
    for (j = 0; j < 4u && QSTACK[q][j] != 127; j++) m |= 1u << ((uint32_t)gtone(c, QSTACK[q][j], 12) % 12u);
    m |= 1u << ((uint32_t)gtone(c, 0, 12) % 12u) | 1u << ((uint32_t)gtone(c, 4, 12) % 12u);
    if (q != Q_SUS2 && q != Q_SUS4) m |= 1u << ((uint32_t)gtone(c, 2, 12) % 12u);
    return m;
}
static uint32_t gci(uint32_t step)                      /* the plan's chord at a step of any track's loop */
{
    uint32_t j = gs.nch ? gs.nch - 1u : 0u, s = gs.len ? step % gs.len : step;
    while (j && gs.ch[j].at > s) j--;
    return j;
}
static const gch_t *gchord(uint32_t step) { return &gs.ch[gci(step)]; }
static const gch_t *gchord_next(uint32_t step) { return &gs.ch[gs.nch ? (gci(step) + 1u) % gs.nch : 0u]; }
static int gchord_starts(uint32_t step) { return gs.len && gchord(step)->at == step % gs.len; }
static uint32_t gchord_pcs(uint32_t step) { return gpcm(gchord(step)); }
static uint32_t gchord_root_pc(uint32_t step) { return (uint32_t)gtone(gchord(step), 0, 12) % 12u; }
/* a chord's colour (F_MAJ F_DOM F_PAR F_FLAT) as moves of its tones off the mode; 0: not a chord this mode can take */
static int gcolour(gch_t *c, uint32_t f)
{
    static const uint8_t AEOL[7] = {0, 2, 3, 5, 7, 8, 10}, ION[7] = {0, 2, 4, 5, 7, 9, 11};
    int32_t have[4], want[4];
    uint32_t k;
    const uint8_t *P = 0;
    for (k = 0; k < 4u; k++) { uint32_t d = c->deg + 2u * k; have[k] = want[k] = gs.sc[d % 7u] + 12 * (int32_t)(d / 7u); }
    if (f == F_MAJ || f == F_DOM) {
        want[1] = have[0] + 4; want[2] = have[0] + 7;
        if (f == F_DOM) want[3] = have[0] + 10;
    } else if (f == F_PAR) P = gminor() ? ION : AEOL;   /* (the parallel mode: major's minor, minor's major) */
    else if (f == F_FLAT && have[0] != AEOL[c->deg]) P = AEOL;   /* (the flat side's: the mode's own when it has it) */
    for (k = 0; P && k < 4u; k++) { uint32_t d = c->deg + 2u * k; want[k] = P[d % 7u] + 12 * (int32_t)(d / 7u); }
    if (P && f == F_FLAT) { want[1] = want[0] + 4; want[2] = want[0] + 7; }
    c->alt = 0;
    for (k = 0; k < 4u; k++) {
        int32_t d = want[k] - have[k];
        if (d > 1 || d < -1) return 0;
        c->alt |= (uint8_t)((d > 0 ? 1u : d < 0 ? 2u : 0u) << (2u * k));
    }
    return 1;
}
static int gtriad_ok(const gch_t *c)                    /* major or minor (diminished: ii and vii in jazz and film, m7b5) */
{
    int32_t t3 = giv(c, 2), t5 = giv(c, 4);
    if (t5 == 7 && (t3 == 3 || t3 == 4)) return 1;
    return t5 == 6 && t3 == 3 && (HXF(gs.hx) == HF_JAZZ || HXF(gs.hx) == HF_CINE) && (c->deg == 1u || c->deg == 6u);
}
/* the quality as this degree of the mode takes it: a natural ninth only (never b9), no 11 over a major third, a 6
 * major, a fourth perfect, a fifth perfect; a coloured chord a triad or a seventh */
static uint32_t gq_fix(const gch_t *c, uint32_t q)
{
    if (c->alt) return q == Q_TRI || q == Q_SUS2 || q == Q_SUS4 || q == Q_POWER || q == Q_ADD9 ? (q == Q_POWER ? q : Q_TRI) : Q_7;
    if ((q == Q_7 || q == Q_9) && giv(c, 2) == 3 && giv(c, 6) == 11 && HXF(gs.hx) != HF_JAZZ && HXF(gs.hx) != HF_CINE)
        q = giv(c, 8) == 14 ? Q_ADD9 : Q_TRI;          /* (a minor-major seventh: the spy's chord, jazz's and film's only) */
    switch (q) {
    case Q_9: case Q_R9: if (giv(c, 8) != 14) q = Q_7; break;
    case Q_ADD9: if (giv(c, 8) != 14) q = Q_TRI; break;
    case Q_11: q = giv(c, 2) == 4 || giv(c, 8) != 14 ? (giv(c, 8) == 14 ? Q_9 : Q_7) : q; break;
    case Q_6: if (giv(c, 5) != 9) q = Q_7; break;
    case Q_SUS4: if (giv(c, 3) != 5) q = giv(c, 1) == 2 ? Q_SUS2 : Q_TRI; break;
    case Q_SUS2: if (giv(c, 1) != 2) q = giv(c, 3) == 5 ? Q_SUS4 : Q_TRI; break;
    case Q_QUART: if (giv(c, 3) != 5 || giv(c, 6) != 10) q = giv(c, 3) == 5 ? Q_SUS4 : Q_TRI; break;
    case Q_POWER: if (giv(c, 4) != 7) q = Q_TRI; break;
    default: break;
    }
    return q;
}
/* a progression the mode and the genre take: every chord major or minor (ii and vii diminished in jazz and film), a
 * secondary dominant only where the genre has them, a borrowed chord only where it borrows */
static int gprog_ok(const gprog_t *p)
{
    uint32_t k;
    for (k = 0; k < p->n; k++) {
        gch_t c = {0, 0, (uint8_t)p->deg[k], 0, 0};
        uint32_t f = QF(p->q[k]);
        if (!gcolour(&c, f) || !gtriad_ok(&c)) return 0;
        if (c.alt && (f == F_DOM ? !(gs.hx & HX_SEC) : f == F_MAJ ? !(gs.hx & HX_RAISE) : !(gs.hx & HX_BOR))) return 0;
        if (HXF(gs.hx) == HF_JAZZ && c.deg == 4u && !c.alt && !gminor() && giv(&c, 6) != 10) return 0;   /* (jazz's V a
                                                         * dominant: lydian's maj7 V is no ii-V) */
    }
    return 1;
}
/* chord j's second half another chord (the plan has room, the chord a bar at least, the new one a chord of the mode) */
static int gsplit(uint32_t j, uint32_t deg, uint32_t q, uint32_t f)
{
    gch_t c;
    uint32_t k, h;
    if (gs.nch >= GCH_N || j >= gs.nch || gs.ch[j].len < 16u) return 0;
    c.deg = (uint8_t)(deg % 7u);
    if (!gcolour(&c, f) || !gtriad_ok(&c)) return 0;
    c.q = (uint8_t)gq_fix(&c, q);
    h = gs.ch[j].len / 2u;
    c.at = (uint8_t)(gs.ch[j].at + h); c.len = (uint8_t)h;
    gs.ch[j].len = (uint8_t)h;
    for (k = gs.nch; k > j + 1u; k--) gs.ch[k] = gs.ch[k - 1u];
    gs.ch[j + 1u] = c;
    gs.nch++;
    return 1;
}
/* the plan: the progression's chords over the loop from its chord rot, each gs.cst steps; then the cadences and the
 * colours the genre takes (their own stream: the same plan every time for the same settings): the minor key's
 * dominant raised before its tonic (the leading tone), jazz's turnaround (ii V in the last chord), a secondary dominant
 * on the second half of the chord before its target, a major key's IV going minor before I */
static void gplan(uint32_t rot)
{
    uint32_t j, n = gs.pn ? gs.pn : 1u, st = gs.cst ? gs.cst : 16u, at, fam = HXF(gs.hx), keep = gq;
    gseed(GS_PLAN);
    while (st > 8u && st * n > gs.len) st /= 2u;        /* (a section's two chords where A had one: half each) */
    gs.nch = 0;
    for (at = 0; at < gs.len && gs.nch < GCH_N; at += st) {
        gch_t *c = &gs.ch[gs.nch];
        uint32_t k = (gs.nch + rot) % n;
        c->at = (uint8_t)at; c->len = (uint8_t)(at + st <= gs.len ? st : gs.len - at);
        c->deg = gs.pdeg[k];
        if (!gcolour(c, QF(gs.pq[k]))) c->alt = 0;
        c->q = (uint8_t)gq_fix(c, QQ(gs.pq[k]));
        gs.nch++;
    }
    if ((gs.hx & HX_RAISE || fam == HF_JAZZ) && gminor() && gs.sc[6] == 10u && gs.nch > 1u)
        for (j = 0; j < gs.nch; j++) {
            gch_t *c = &gs.ch[j];
            if (c->deg != 4u || c->alt || gs.ch[(j + 1u) % gs.nch].deg != 0u) continue;
            if (gcolour(c, F_MAJ)) c->q = (uint8_t)gq_fix(c, c->q == Q_TRI || c->q == Q_POWER ? c->q : Q_7);
            else c->alt = 0;
        }
    if (fam == HF_JAZZ && gs.complex > 30u && gs.nch && gs.ch[gs.nch - 1u].deg == 0u && gs.ch[gs.nch - 1u].len >= 16u) {
        gch_t *c = &gs.ch[gs.nch - 1u], keep = *c;
        c->deg = 1; c->alt = 0;
        if (gtriad_ok(c)) {
            c->q = (uint8_t)gq_fix(c, Q_7);
            if (!gsplit(gs.nch - 1u, 4, Q_7, gminor() ? F_MAJ : 0u)) *c = keep;
        } else *c = keep;
    }
    if ((gs.hx & HX_SEC) && gs.complex > 45u && gch(fam == HF_JAZZ ? 70u : 45u))
        for (j = 0; j + 1u < gs.nch; j++) {
            const gch_t *x = &gs.ch[j + 1u];
            uint32_t d = x->deg;
            if (x->alt || !(d == 1u || d == 2u || d == 3u || d == 5u) || gs.ch[j].deg == (d + 4u) % 7u) continue;
            if (gsplit(j, d + 4u, Q_7, F_DOM)) break;
        }
    if ((gs.hx & HX_BOR) && !gminor() && gs.complex > 45u && gch(40))
        for (j = 0; j + 1u < gs.nch; j++)
            if (gs.ch[j].deg == 3u && !gs.ch[j].alt && gs.ch[j + 1u].deg == 0u && gsplit(j, 3, Q_TRI, F_PAR)) break;
    gq = keep;                                          /* (the caller's stream as it was) */
}

/* ---------------------------------------------------------------------------------------------- the voicing --- */
enum { VO_CLOSE, VO_OPEN, VO_PLANE };
/* (0.8.3) a chord voiced inside [lo, hi]: of its inversions and spreads, the one nearest the last voicing (the least
 * motion, each voice to its nearest old one, the common tones held, the top voice steady); no second below G3, no close
 * third at the very bottom; CLOSE keeps the hand inside a tenth, OPEN (washes, film) spreads it (drop 2: the second
 * voice from the top an octave down; a triad's middle an octave up); PLANE the same shape moved, the root at the bottom
 * (techno, impressionism). Sorted low to high, no unisons */
static uint32_t gvoice(const gch_t *c, uint32_t q, int32_t lo, int32_t hi, int32_t *prev, uint32_t *np, uint32_t mode, int32_t *out)
{
    int32_t pc[4], best[4], cd[4], bcost = 0x7FFFFFFF;
    uint32_t n = 0, j, r, v, k;
    for (j = 0; j < 4u && QSTACK[q][j] != 127; j++) pc[n++] = gtone(c, QSTACK[q][j], 0);
    if (!n) return 0;
    for (r = 0; r < (mode == VO_PLANE ? 1u : n); r++) {
        int32_t base[4], o;
        for (j = 0; j < n; j++) base[j] = j + r < n ? pc[j + r] : pc[j + r - n] + 12;
        for (o = -1; o <= 10; o++) {
            int32_t sh = lo + (((base[0] - lo) % 12) + 12) % 12 + 12 * o - base[0];
            if (base[0] + sh < lo || base[0] + sh >= lo + 24) continue;
            for (v = 0; v < (mode == VO_PLANE ? 1u : 2u); v++) {
                int32_t cost = 0, span;
                for (j = 0; j < n; j++) cd[j] = base[j] + sh;
                if (v) {                                /* (the spread) */
                    if (n == 4u) cd[2] -= 12; else if (n == 3u) cd[1] += 12; else continue;
                    for (j = 1; j < n; j++) for (k = j; k > 0 && cd[k] < cd[k - 1]; k--) { int32_t x = cd[k]; cd[k] = cd[k - 1]; cd[k - 1] = x; }
                }
                if (cd[0] < lo || cd[n - 1u] > hi) continue;
                for (j = 1; j < n; j++) {
                    if (cd[j] <= cd[j - 1]) break;
                    if (cd[j - 1] < 55 && cd[j] - cd[j - 1] <= 2) break;   /* (no seconds below G3) */
                }
                if (j < n) continue;
                if (cd[0] < 52 && n > 1u && cd[1] - cd[0] < 5) cost += 6;   /* (a close third at the bottom: mud) */
                span = cd[n - 1u] - cd[0];
                if (*np && mode == VO_PLANE) cost += cd[0] > prev[0] ? cd[0] - prev[0] : prev[0] - cd[0];
                else if (*np) {                         /* (voice by voice, low to high; each to its nearest
                                                         * old one when their numbers differ; a common tone held) */
                    for (j = 0; j < n; j++) {
                        int32_t d = 127, e, com = 0;
                        for (k = 0; k < *np; k++) { e = cd[j] - prev[k]; if (e < 0) e = -e; if (e < d) d = e; com |= !e; }
                        if (n == *np) { d = cd[j] - prev[j]; if (d < 0) d = -d; }
                        cost += 2 * d - (com ? 3 : 0);
                    }
                } else {                                /* (the first: in the middle of the range) */
                    int32_t m = (cd[0] + cd[n - 1u]) / 2 - (lo + hi) / 2 + 2;
                    cost += m < 0 ? -m : m;
                }
                if (mode == VO_OPEN) cost += span < 12 ? 6 : 0;
                else if (span > 16) cost += 10 + (span - 16) * 2;
                if (cost < bcost) { bcost = cost; for (j = 0; j < n; j++) best[j] = cd[j]; }
            }
        }
    }
    if (bcost == 0x7FFFFFFF)                            /* (nothing fits: the root position from lo) */
        for (j = 0; j < n; j++) best[j] = pc[j] + lo + (((pc[0] - lo) % 12) + 12) % 12 - pc[0];
    for (j = 0; j < n; j++) { out[j] = best[j]; prev[j] = best[j]; }
    *np = n;
    return n;
}
/* the voicing family of the genre's chords */
static uint32_t gvo_mode(void)
{
    uint32_t f = HXF(gs.hx);
    return gs.vm == VM_PLANE ? VO_PLANE : f == HF_COLOR || f == HF_CINE ? VO_OPEN : VO_CLOSE;
}

/* -------------------------------------------------------------------------------------------------- drums --- */
/* lane k's level at step p (gen_drum_maps.h GM_LANE: a nibble a step; the text's '.' 0, '1'..'9' 26 a step, 'X' 255) */
static uint32_t gm_level(uint32_t k, uint32_t p)
{
    uint32_t v = (uint32_t)(GM_LANE[k][(p >> 1) & 7u] >> ((p & 1u) ? 0 : 4)) & 15u;
    return v == 10u ? 255u : v * 26u;
}
static void gdrum_clear_region(track_t *t, uint32_t from, uint32_t to, uint32_t lanes)
{
    uint32_t i;
    for (i = from; i < to; i++) {
        step_t *s = &t->step[i];
        s->hit &= (uint8_t)~lanes; s->acc &= s->hit;
        if (!s->hit) gclear(s);
    }
}
/* (0.9.18) a roll on lane l of step s alone (its mode x2 / x4: n 2, 3..4), not the step's RATCH: the step's other
 * sounds (a kick under the hat) and a hit recorded live into it never roll with it */
static void glane_rat(step_t *s, uint32_t l, uint32_t n)
{
    step_set_lmode(s, l, n > 2u ? LM_X4 : LM_X2);
}
static void gdrum_hit(track_t *t, uint32_t i, uint32_t lane, int32_t vel, int acc)
{
    step_t *s = &t->step[i];
    if (s->time != ST_NOTE || !s->hit) { gclear(s); s->time = ST_NOTE; s->vel = (uint8_t)clamp(vel, 30, 127); }
    else if (!acc) s->vel = (uint8_t)clamp((s->vel + vel) / 2, 30, 127);
    s->hit |= (uint8_t)(1u << lane);
    if (acc) s->acc |= (uint8_t)(1u << lane); else s->acc &= (uint8_t)~(1u << lane);
}
/* (0.8.6) EXPLORE's drums: a sound of a step its own way (the DRUM-X octaves: x2 x4 x8, SHORT GHOST FLAM; x8 a hat's
 * or the rim's only), hits off the grid (rushed, laid back), a hit's chance (never the kick's) */
static void gx_drums(track_t *t, uint32_t len)
{
    uint32_t i, l;
    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        if (s->time != ST_NOTE || !s->hit) continue;
        if (gch(14u + gs.complex / 8u)) {
            uint32_t hl[8], nh = 0, m;
            for (l = 0; l < 8u; l++) if ((s->hit >> l) & 1u) hl[nh++] = l;
            l = hl[gr() % nh];
            m = gpickw(GX_LM_W, LM_N);
            if (m == LM_X8 && l != 3u && l != 6u) m = LM_X4;
            step_set_lmode(s, l, m);
        }
        if (!s->acc && gch(12)) ST_MICRO_SET(s, grr(-4, 4) * 4);   /* (sixteenths: 0.9.1's MICRO is in 64ths) */
        if (!(s->hit & 1u) && gch(8)) step_set_chance(s, (uint32_t)grr(40, 85));
    }
}
static void gen_drums_idm(track_t *t, uint32_t len)
{
    uint32_t i, kb = (uint32_t)grr(3, 6), ks = (uint32_t)grr(2, 4), kh = (uint32_t)grr(7, 13), rot = (uint32_t)grr(0, 7);
    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        uint32_t h = 0, b = i / 16u;
        if (euclid(i, kb, 16, rot + (b == 3u ? 2u : 0u))) h |= 1u;
        if (euclid(i, ks, 16, rot + 4u) && !(h & 1u)) h |= 1u << (gch(50) ? 1 : 6);
        if (euclid(i, kh + (b & 1u) * 2u - (b == 2u ? 3u : 0u), 16, b) && gch(40 + gs.amt[GP_DRUMS] / 2u)) h |= 1u << (gch(20) ? 4 : 3);
        if (gch(gs.complex / 10u)) h |= 1u << (5u + gr() % 3u);
        if (!h) continue;
        s->time = ST_NOTE; s->hit = (uint8_t)h; s->acc = (uint8_t)(i % 4u == 0u ? h & 1u : 0u);
        s->vel = (uint8_t)(h & 1u ? 104 : grr(70, 100));
        if ((h & 8u) && gch(25)) glane_rat(s, 3u, (uint32_t)grr(2, 4));
        if (!(h & 1u) && gch(30)) step_set_chance(s, (uint32_t)grr(45, 85));
    }
}
static void gen_drums(track_t *t, uint32_t len)
{
    const ggenre_t *g = gs.g;
    uint8_t map[8];                                     /* (0.9.7) lane numbers (gen_drum_maps.h; 0: none) */
    static const int8_t OFF[8] = {40, 20, 20, 0, 0, -20, -20, -20};
    uint32_t a = gs.amt[GP_DRUMS], dens = (uint32_t)clamp(40 + (int32_t)a * 2 + ((int32_t)gs.energy - 50) / 2, 20, 255), i, l, bars = len / 16u ? len / 16u : 1u;
    /* (0.6.93) ENERGY: the density and the velocities with it, the hats sixteenths above 66, the percussion thinned under 34 */
    uint32_t chaos = gs.complex * 40u / 100u, ng = (g->ghosts * a + 50u) / 100u + (gs.complex > 60u);
    const uint8_t *cell = HAT_CELL[g->hats];
    gseed(GS_DRUMS);
    gs.kick = gs.snare = 0;
    for (l = 0; l < 8u; l++) map[l] = DRUM_MAP_I[g->drum][l];
    if (g->drum != DM_IDM && g->drum != DM_NONE && g->drum != DM_SPARSE) {   /* (0.6.97) a throw's own top end: the hats,
                                                         * the open hats and the percussion from the pools now and then;
                                                         * the snare and the clap swapped now and then */
        if (gch(50)) map[3] = HAT_POOL_I[gr() % 8u];
        if (gch(40)) map[4] = OH_POOL_I[gr() % 6u];
        if (gch(35)) map[6] = RS_POOL_I[gr() % 6u];
        if (gch(18)) map[7] = CB_POOL_I[gr() % 4u];
        if (gch(30)) map[5] = TM_POOL_I[gr() % 4u];
        if (map[1] && map[2] && gch(30)) { uint8_t x = map[1]; map[1] = map[2]; map[2] = x; }
    }
    if (g->drum == DM_IDM) {
        gen_drums_idm(t, len);
        for (i = 0; i < len; i++) { gs.kick |= (uint64_t)(t->step[i].hit & 1u) << i; gs.snare |= (uint64_t)((t->step[i].hit >> 1) & 1u) << i; }
        if (gx.on) gx_drums(t, len);
        return;
    }
    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        uint32_t b = i / 16u, p = i % 16u, h = 0, acc = 0, hat_only = 1, lv_sum = 0, lv_n = 0, ghost_lv = 0;
        for (l = 0; l < 8u; l++) {
            uint32_t lv = map[l] ? gm_level(map[l], p) : 0u, lim;
            int32_t d;
            if (!lv) continue;
            if (lv < 230u && b) {                       /* (Grids: a perturbation a bar, the first bar pure) */
                uint32_t k = chaos * (b % 4u == 3u ? 2u : b % 2u ? 1u : 0u) / 2u;
                if (k) lv += gr() % (k + 1u);
            }
            d = (int32_t)dens + OFF[l];
            lim = (uint32_t)clamp(d, 0, 255);
            if (lv <= 255u - lim) continue;
            if (l >= 3u && lv < 230u && a < 100u && gr() % 100u >= 55u + a * 45u / 100u) continue;   /* (0.6.95) the hats
                                                         * and the percussion thinned by the amount, a hit at a time */
            h |= 1u << l;
            if (lv >= 230u) acc |= 1u << l;
            else { lv_sum += lv; lv_n++; }
            if (l < 3u || l > 4u) hat_only = 0;
            if (lv < 90u && l < 3u) ghost_lv = lv;
        }
        if (!h) continue;
        s->time = ST_NOTE; s->hit = (uint8_t)h; s->acc = (uint8_t)(acc & h);
        {
            int32_t vel = lv_n ? 56 + (int32_t)(lv_sum / lv_n) * 58 / 255 : 100;
            if (ghost_lv) vel = 36 + (int32_t)ghost_lv * 20 / 90;
            if (hat_only) vel = vel * cell[p % 4u] / 100;
            if (!(acc & h)) vel = vel * (88 + (int32_t)gs.energy / 4) / 100;
            if (gs.human) vel += grr(-(int32_t)gs.human / 12, (int32_t)gs.human / 12);
            s->vel = (uint8_t)clamp(vel, 30, 127);
        }
    }
    if (gs.energy > 66u && map[3]) {                 /* the hats driven: the empty sixteenth after a closed hat, softly */
        uint8_t ch[NSTEP];
        for (i = 0; i < len; i++) ch[i] = (uint8_t)(t->step[i].time == ST_NOTE && (t->step[i].hit & 8u));
        for (i = 1; i < len; i++) {
            step_t *s = &t->step[i];
            if ((s->time == ST_NOTE && (s->hit & 0x18u)) || !ch[i - 1u] || !gch(55 + gs.energy / 4u)) continue;
            gdrum_hit(t, i, 3, 44 + (int32_t)gs.energy / 5, 0);
        }
    } else if (gs.energy < 34u) {                       /* the room: half the open hats and the percussion gone */
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            if (s->time != ST_NOTE || !(s->hit & 0xD0u) || !gch(50)) continue;
            s->hit &= (uint8_t)~0xD0u; s->acc &= s->hit;
            if (!s->hit) gclear(s);
        }
    }
    for (i = 0; i < len && ng; i++) {                   /* the snare's ghosts: the best positions first, a bar at a time */
        uint32_t b = i / 16u, k, placed = 0;
        if (i % 16u) continue;
        for (k = 0; k < 12u && placed < ng; k++) {
            uint32_t p = GHOST_RANK[k], j = b * 16u + p;
            step_t *s = &t->step[j];
            if (j >= len || (s->time == ST_NOTE && (s->hit & 6u)) || !gch(55 + gs.complex / 3u)) continue;
            if (p && t->step[j - 1u].time == ST_NOTE && (t->step[j - 1u].hit & 2u) && (t->step[j - 1u].acc & 2u)) continue;
            gdrum_hit(t, j, 1, grr(34, 50), 0);
            placed++;
        }
    }
    if (gs.complex > 20u) {                             /* a variation on the second and fourth bars: a kick added on a
                                                         * weak step, a snare dragged, a perc moved */
        for (i = 16; i < len; i++) {
            uint32_t b = i / 16u, p = i % 16u;
            step_t *s = &t->step[i];
            if (!(b & 1u) || p % 2u == 0u) continue;
            if (s->time != ST_NOTE && gch(8 + gs.complex / 8u) && (p == 7u || p == 10u || p == 11u || p == 14u) && g->kick_mode != KM_ANSWER) {
                gdrum_hit(t, i, 0, 80, 0);
            } else if (s->time == ST_NOTE && (s->hit & 0xC0u) && gch(gs.complex / 4u)) {
                s->hit ^= (uint8_t)(s->hit & 0xC0u) ^ (uint8_t)(((s->hit & 0x40u) << 1) | ((s->hit & 0x80u) >> 1));
                s->acc &= s->hit;
            }
        }
    }
    {   /* the fill: the phrase's last bar (and half of one at the fourth bar of eight); the genre's kind */
        uint32_t fl = gs.drum_fill ? gs.drum_fill : g->fills, last = bars - 1u, base = last * 16u, k;
        int32_t e = (int32_t)gs.energy;
        if (bars >= 2u && fl != FL_NONE && (bars >= 4u || gs.drum_fill || gch(50))) {
            uint32_t lane = map[1] ? 1u : map[2] ? 2u : 6u;
            switch (fl) {
            case FL_ROLL:
                gdrum_clear_region(t, base + 12u, base + 16u, 0x10u);
                for (k = 0; k < 4u; k++) {
                    gdrum_hit(t, base + 12u + k, lane, 70 + (int32_t)k * 15, k == 3u);
                    if (e > 55 && k >= 2u) glane_rat(&t->step[base + 12u + k], lane, 2);
                }
                if (bars >= 8u) { gdrum_clear_region(t, base + 8u, base + 12u, 0x10u); for (k = 0; k < 4u; k++) gdrum_hit(t, base + 8u + k, lane, 50 + (int32_t)k * 5, 0); }
                break;
            case FL_TOM: {
                static const uint8_t TM[8] = {1, 0, 1, 1, 0, 1, 0, 1};
                gdrum_clear_region(t, base + 8u, base + 16u, 0x18u);
                for (k = 0; k < 8u; k++) if (TM[k]) gdrum_hit(t, base + 8u + k, 5, 88 + (int32_t)k * 3, k == 0u || k == 5u);
                if (bars >= 4u && len >= 16u) gdrum_hit(t, 0, 4, 110, 1);   /* (a crash on the one) */
                break;
            }
            case FL_DROP:
                gdrum_clear_region(t, base + 8u, base + 16u, 0x01u);
                gdrum_hit(t, base + 15u, 4, 100, 1);
                break;
            case FL_HAT:
                for (k = 12; k < 16u; k++) { gdrum_hit(t, base + k, 3, 70 + (int32_t)(k - 12u) * 12, 0); glane_rat(&t->step[base + k], 3u, k < 14u ? 2u : 3u); }
                break;
            case FL_LINEAR: {
                static const uint8_t BD[8] = {1, 0, 1, 0, 1, 0, 0, 1}, SD[8] = {0, 1, 0, 1, 0, 1, 1, 0};
                gdrum_clear_region(t, base + 8u, base + 16u, 0x1Fu);
                for (k = 0; k < 8u; k++) {
                    if (BD[k]) gdrum_hit(t, base + 8u + k, 0, 100, k == 0u);
                    if (SD[k]) gdrum_hit(t, base + 8u + k, 1, 84 + (int32_t)k * 4, k == 6u);
                }
                break;
            }
            case FL_KICK16:
                for (k = 12; k < 16u; k++) gdrum_hit(t, base + k, 0, 96, 1);
                break;
            case FL_DUB:
                gdrum_clear_region(t, base + 12u, base + 16u, 0x46u);
                gdrum_hit(t, base + 12u, 6, 110, 1);
                break;
            default:                                    /* FL_BREAK: the last beat silent, then the one */
                gdrum_clear_region(t, base + 12u, base + 16u, 0xFFu);
                if (len >= 16u) gdrum_hit(t, 0, 4, 110, 1);
                break;
            }
        }
        if (bars >= 8u && fl != FL_NONE && g->kick_mode != KM_DOUBLE && gch(30 + gs.complex / 3u))
            gdrum_clear_region(t, (bars - 2u) * 16u + 12u, (bars - 2u) * 16u + 16u, 0x01u);   /* (a breath before the fill) */
    }
    if (g->drum == DM_TRAP || g->drum == DM_DUBSTEP || g->drum == DM_UKG) {   /* (0.6.93) the hats' rolls: a step before the
                                                         * snare and the bar's end, sixteenth or triplet rolls */
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            uint32_t p = i % 16u;
            if (s->time != ST_NOTE || !(s->hit & 8u) || (s->hit & 3u)) continue;
            if ((p == 6u || p == 14u || p == 10u) && gch(35 + gs.complex / 2u)) glane_rat(s, 3u, (uint32_t)grr(2, p == 14u ? 4 : 3));
        }
    }
    for (i = 0; i < len; i++) {                         /* the snare laid back where the genre plays late; the kick's steps */
        step_t *s = &t->step[i];
        if (s->time != ST_NOTE) continue;
        gs.kick |= (uint64_t)(s->hit & 1u) << i;
        gs.snare |= (uint64_t)((s->hit >> 1) & 1u) << i;
        if (g->sd_micro && gs.human && (s->hit & 2u) && !(s->hit & 1u)) ST_MICRO_SET(s, g->sd_micro * 4);   /* (16ths) */
        if (s->acc & ~s->hit) s->acc &= s->hit;
    }
    if (gx.on) gx_drums(t, len);
}

/* --------------------------------------------------------------------------------------------------- bass --- */
static int32_t gbass_root(int32_t lo, const gch_t *c)   /* a chord's root as the bass plays it: in [lo, lo + 12) */
{
    int32_t n = gtone(c, 0, lo);
    while (n >= lo + 12) n -= 12;
    while (n < lo) n += 12;
    return n;
}
/* (0.8.3) an archetype's degree over the chord as the plan has it, from its root as played: '3' its third (a
 * suspension's second or fourth), '5' its fifth, '7' its seventh, '2' '6' '9' the mode's steps over the root (a coloured
 * chord: its root, fifth, octave: never a step against its own altered tones) */
static int32_t gbass_tone(const gch_t *c, int32_t root, char ch)
{
    int32_t s;
    switch (ch) {
    case '3': s = c->q == Q_SUS2 ? 1 : c->q == Q_SUS4 ? 3 : 2; break;
    case '5': s = 4; break;
    case '7': s = 6; break;
    case '2': s = c->alt ? 0 : 1; break;
    case '6': s = c->alt ? 4 : 5; break;
    case '9': s = c->alt ? 7 : 8; break;
    default: s = 0; break;
    }
    return root + giv(c, s);
}
static void gen_acid(track_t *t, uint32_t len, int32_t lo)
{
    static const uint8_t W[6] = {55, 15, 10, 10, 5, 5};   /* R 8 b7 5 b3 2 */
    static const char D[6] = {'R', '8', '7', '5', '3', '2'};
    uint8_t pt[16], on[16];
    uint32_t i, b, bars = len / 16u ? len / 16u : 1u;
    (void)t;
    for (i = 0; i < 16u; i++) {
        on[i] = (uint8_t)(i % 4u == 0u || gch(45 + gs.complex / 3u));
        pt[i] = (uint8_t)gpickw(W, 6);
    }
    for (b = 0; b < bars; b++) {
        uint32_t na = (uint32_t)grr(3, 5), ns = (uint32_t)grr(2, 3), k, tries;
        uint8_t acc[16] = {0}, sl[16] = {0};
        for (tries = 0, k = 0; k < na && tries < 32u; tries++) { uint32_t p = gr() % 16u; if (on[p] && !acc[p]) { acc[p] = 1; k++; } }
        for (tries = 0, k = 0; k < ns && tries < 32u; tries++) {
            uint32_t p = gr() % 15u;
            if (on[p] && on[p + 1u] && !sl[p]) { sl[p] = 1; k++; if (pt[p + 1u] == 0u && gch(50)) pt[p + 1u] = 1; }
        }
        for (i = 0; i < 16u; i++) {
            uint32_t s = b * 16u + i;
            const gch_t *c;
            int32_t n[1], r;
            if (s >= len || !on[i]) continue;
            c = gchord(s);
            r = gbass_root(lo, c);
            n[0] = gchord_starts(s) ? r : pt[i] == 1u ? r + 12 : gbass_tone(c, r, D[pt[i]]);   /* (the root at a change) */
            gnote(&t->step[s], n, 1, acc[i] ? 112 : 90, (acc[i] ? SF_ACCENT : 0u) | (sl[i] ? SF_SLIDE : 0u));
        }
    }
}
static int32_t gbass_near(int32_t lo, const gch_t *c, int32_t ref)   /* (a walk's root: the octave nearest the line) */
{
    int32_t n = gbass_root(lo, c);
    if (ref < 0) return n;
    if (n + 12 - ref < ref - n && n + 12 <= lo + 24) n += 12;
    if (ref - (n - 12) < n - ref && n - 12 >= lo - 3) n -= 12;
    return n;
}
/* (0.9.7) an archetype's note and flag at step i (gen_bass.h: the text's characters) */
#define BA_NOTE(c) (".=R23456789ALNSx"[(c) & 15u])
#define BA_FLAG(c) (".asg"[((c) >> 4) & 3u])
/* (0.9.17) the archetype as this throw plays it: one to three of its steps moved (a ghost or a soft root after a note
 * on an off sixteenth, a weak root up the octave or to the fifth, a weak note left out, a note a sixteenth late or
 * early), the same in every bar (a riff, its own): until 0.9.16 a genre's throws played one of its three archetypes as
 * written, the same bass in a third of them (MICRO HOUSE: as one of the 8 before in 60 %) */
static void gba_vary(uint8_t *bc, uint32_t alen)
{
    uint32_t n = (uint32_t)grr(1, 2 + (int32_t)gs.complex / 40), j, tries;
    for (j = 0, tries = 0; j < n && tries < 24u; tries++) {
        uint32_t p = 1u + gr() % (alen - 1u), q = (p + 1u) % alen, c = bc[p] & 15u, pc = bc[p - 1u] & 15u, op = gr() % 4u;
        if (!(p % 4u) || (bc[q] & 15u) == 1u) continue;  /* (the beats kept; a note held on kept whole) */
        if (op == 0u && !c && (p & 1u) && pc > 1u) bc[p] = gch(50) ? 15u : 2u | 3u << 4;
        else if (op == 1u && c == 2u) bc[p] = (uint8_t)((bc[p] & 0xF0u) | (gch(60) ? 9u : 6u));
        else if (op == 2u && (c == 2u || c == 6u || c == 9u) && pc != 0u) bc[p] = 0;
        else if (op == 3u && q % 4u && (!c) != !(bc[q] & 15u) && c != 1u) { uint8_t x = bc[p]; bc[p] = bc[q]; bc[q] = x; }
        else continue;
        j++;
    }
}
static void gen_bass(track_t *t, uint32_t len)
{
    const ggenre_t *g = gs.g;
    const barch_t *a = &BASS_ARCH[gs.ba];
    int32_t lo = g->bass_lo, prev = -1, root0 = -1;
    uint32_t i, alen = 16u * a->bars, held = 0, walk = gs.ba == BA_WALK || gs.ba == BA_WALK2 || gs.ba == BA_TWOFEEL;
    uint8_t bc[64];
    gseed(GS_BASS);
    if (gs.ba == BA_ACID) { gen_acid(t, len, lo); return; }
    memcpy(bc, &BA_STEP[a->at], alen);
    if (!walk) gba_vary(bc, alen);
    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        char c = BA_NOTE(bc[i % alen]), f = BA_FLAG(bc[i % alen]);
        const gch_t *cc = gchord(i), *nc = gchord_next(i);
        int32_t root, n[1], vel = 96, same = nc == cc || (nc->deg == cc->deg && nc->alt == cc->alt);
        uint32_t fl = 0, chg = gchord_starts(i);
        if (chg && i % 16u && (c == '.' || c == '=') && !(GKICK(i) && g->kick_mode == KM_ANSWER)) c = 'R';   /* (a chord
                                                         * that comes in mid-bar: its root there) */
        if (c == '.') { held = 0; continue; }
        if (c == '=') { if (held) dstep_tie(s); continue; }
        if (GKICK(i) && i % 16u && (g->kick_mode == KM_ANSWER || g->kick_mode == KM_INTERLOCK) && c != 'x' && c != 'r' && !chg) {
            held = 0; continue;                         /* (the kick's step is the kick's) */
        }
        root = walk ? gbass_near(lo, cc, chg ? prev : root0) : gbass_root(lo, cc);   /* (a walk: each chord's root in the
                                                         * octave nearest the line, kept through its chord) */
        if (chg || root0 < 0) root0 = root;
        switch (c) {
        case '7':                                       /* (a seventh alone over a major one with a major seventh: its
                                                         * sixth, the reggae's and the funk's note; in a run 6 7 8 it passes) */
            n[0] = gbass_tone(cc, root, giv(cc, 6) == 11 && giv(cc, 2) == 4 && BA_NOTE(bc[(i + alen - 1u) % alen]) != '6' &&
                                        BA_NOTE(bc[(i + 1u) % alen]) != '8' ? '6' : '7');
            break;
        case '2': case '3': case '5': case '6': case '9': n[0] = gbass_tone(cc, root, c); break;
        case 'L': n[0] = gbass_tone(cc, root, '5') - 12; break;
        case '8': n[0] = root + 12; break;
        case 'A': case 'B': {                           /* (into the next root as it will sound: the loop's first note
                                                         * when the loop closes) */
            int32_t r2 = nc == &gs.ch[0] && t->step[0].time == ST_NOTE ? t->step[0].note[0] : walk ? gbass_near(lo, nc, prev) : gbass_root(lo, nc);
            n[0] = same ? gbass_tone(cc, root, '5') : r2 + (c == 'A' ? -1 : 1);
            break;
        }
        case 'N': n[0] = gbass_root(lo, nc); break;
        case 'S': {                                     /* a step of the mode towards the next root */
            int32_t r2 = gbass_root(lo, nc);
            if (same) n[0] = gbass_tone(cc, root, '2');
            else n[0] = r2 + (r2 > root ? gnd(0, nc->deg - 1) - gnd(0, nc->deg) : gnd(0, nc->deg + 1) - gnd(0, nc->deg));
            break;
        }
        default: n[0] = root; break;                    /* R r x */
        }
        if (chg && c != 'x') n[0] = c == '8' ? root + 12 : root;   /* (0.8.3: the root at every change) */
        if (n[0] > lo + 26) n[0] -= 12;                /* (two octaves from the root's: the octave jumps live) */
        if (n[0] < lo - 7) n[0] += 12;
        prev = n[0];
        if (c == 'r') vel = 70;
        if (c == 'x') vel = 42;
        if (f == 'g') vel = 50;
        if (f == 'a') { vel = 110; fl |= SF_ACCENT; }
        if (f == 's') fl |= SF_SLIDE;
        if (gs.human) vel += grr(-(int32_t)gs.human / 10, (int32_t)gs.human / 10);
        gnote(s, n, 1, vel, fl);
        held = 1;
    }
    if (g->kick_mode == KM_DOUBLE || g->kick_mode == KM_INTERLOCK) {   /* the kick doubled (DOUBLE: on its steps when the
                                                         * bass rests), interlocked (the step after it) */
        for (i = 0; i < len; i++) {
            uint32_t j = g->kick_mode == KM_DOUBLE ? i : i + 1u;
            int32_t n[1];
            if (!GKICK(i) || j >= len || t->step[j].time != ST_REST || dsounding(t, j) >= 0) continue;
            if (!gch(g->kick_mode == KM_DOUBLE ? 30 + gs.amt[GP_BASS] / 4u : 35)) continue;
            n[0] = gbass_root(lo, gchord(j));
            gnote(&t->step[j], n, 1, g->kick_mode == KM_DOUBLE ? 92 : 72, 0);
        }
    }
    if (len >= 64u && gs.complex > 30u && a->bars < 4u) {   /* the fourth bar's pickup: an approach into the next root */
        uint32_t j = 62;
        const gch_t *cc = gchord(63), *nc = gchord(0);
        int32_t n[1];
        if (t->step[j].time == ST_REST && t->step[j + 1u].time == ST_REST && gch(60)) {
            int32_t r = gbass_root(lo, cc);
            n[0] = nc->deg == cc->deg && nc->alt == cc->alt ? gbass_tone(cc, r, '5') : gbass_root(lo, nc) - 1;
            if (n[0] > lo + 26) n[0] -= 12;
            gnote(&t->step[j], n, 1, 84, 0);
        }
    }
    if (gs.amt[GP_BASS] < 60u) {                        /* a thinner bass: the weak notes thinned (never the note an
                                                         * approach resolves into) */
        int32_t last = -1;
        for (i = 0; i < len; i++) {
            step_t *s = &t->step[i];
            int keep;
            if (s->time != ST_NOTE) continue;
            keep = last >= 0 && !gin_mode(last);
            last = s->note[0];
            if (!keep && i % 4u && !(s->flags & SF_ACCENT) && gin_mode(s->note[0]) && gr() % 100u < (60u - gs.amt[GP_BASS])) {
                gclear(s);
                if (i + 1u < len && t->step[i + 1u].time == ST_TIE) gclear(&t->step[i + 1u]);
            }
        }
    }
    for (i = 0; i < len; i++) {                         /* (an approach left with nothing to go to: its chord's root) */
        step_t *s = &t->step[i];
        const step_t *x;
        uint32_t j;
        if (s->time != ST_NOTE || gin_mode(s->note[0])) continue;
        for (j = 1; j < len && t->step[(i + j) % len].time != ST_NOTE; j++) {}
        x = &t->step[(i + j) % len];
        if (j < len && (x->note[0] - s->note[0] == 1 || s->note[0] - x->note[0] == 1)) continue;
        if ((gpcm(gchord(i)) >> (s->note[0] % 12u)) & 1u) continue;
        s->note[0] = (uint8_t)gbass_root(lo, gchord(i));
    }
}

/* -------------------------------------------------------------------------------------------------- chords --- */
/* the chord at step i voiced for a track (its own last voicing): the pads' rootless where jazz has the bass on the root */
static uint32_t gchord_at(uint32_t i, int32_t lo, int32_t hi, int32_t *n, int32_t *prev, uint32_t *np, uint32_t mode, int rootless)
{
    const gch_t *c = gchord(i);
    uint32_t q = c->q;
    if (rootless && (q == Q_7 || q == Q_9) && !c->alt && giv(c, 8) == 14) q = Q_R9;
    return gvoice(c, q, lo, hi, prev, np, mode, n);
}
static void gen_pads(track_t *t, uint32_t len)
{
    const ggenre_t *g = gs.g;
    uint32_t i, a = gs.amt[GP_CHORDS], last = 0xFFFFu, cnt = 0, style = g->pads, mode = gvo_mode(), fam = HXF(gs.hx);
    int32_t n[4];
    int rootless = (fam == HF_JAZZ || (fam == HF_JAZZY && gs.vm == VM_RICH)) && gs.act[RL_BASS];
    uint8_t dub[16] = {0}, comp[16] = {0}, brk[16] = {0};
    uint32_t off, sh;
    gseed(GS_CHORDS);
    gs.nvo = 0;
    {   /* the bar figures kept the loop through */
        static const uint8_t AT[6] = {6, 10, 14, 7, 11, 13}, CP[6] = {2, 6, 7, 11, 14, 15}, BR[6] = {0, 3, 6, 10, 11, 14};
        uint32_t m = (uint32_t)grr(1, 2) + (gs.energy > 66u), j;
        dub[2] = 1;
        for (j = 0; j < m; j++) dub[AT[gr() % 6u]] = 1;
        for (j = 0, m = (uint32_t)grr(3, 5); j < m; j++) comp[CP[(gr() + j * 2u) % 6u]] = 1;
        comp[gch(50) ? 6u : 14u] = 1;                   /* (the anticipation of 3 or of the bar) */
        for (j = 0, m = (uint32_t)grr(3, 4); j < m; j++) brk[BR[gr() % 6u]] = 1;
        {   /* (0.9.17) a held chord's own place: on the change, or an eighth, a beat, a beat and a half late; a sparse
             * one held to its end or for a dotted quarter (the held styles came out the same piece after piece) */
            static const uint8_t OFS[6] = {0, 0, 0, 2, 4, 6};
            off = OFS[gr() % 6u];
            sh = style == CS_SPARSE && gch(40) ? 6u : 0u;
        }
    }
    for (i = 0; i < len; i++) {
        step_t *s = &t->step[i];
        const gch_t *c = gchord(i);
        uint32_t pp = i % gs.len - c->at, p = i % 16u, b = i / 16u, cl = c->len;
        int on = 0, vel = 80, hold = 0;
        switch (style) {
        case CS_HOLD: on = pp == (cl > off ? off : 0u); hold = (int)cl - 1; break;
        case CS_SWELL: on = pp == (cl > off ? off : 0u); hold = (int)cl - 1; vel = 72; break;
        case CS_STAB: on = (p % 4u == 2u && gch(40 + a / 2u)) || (pp == 0u && gch(50)); vel = p % 4u == 2u ? 84 : 92; break;
        case CS_PULSE: on = i % (gs.energy > 66u ? 2u : 4u) == 0u && !(p == 12u && gch(40)); hold = gch(40); vel = p % 4u ? 76 : 86; break;
        case CS_DUB: on = dub[p]; vel = p == 2u ? 92 : 78; break;
        case CS_SKANK: on = p % 4u == 2u; vel = 84; break;
        case CS_COMP: on = (comp[p] && gch(70 + a / 4u)) || (p == 0u && gch(40)) || (!comp[p] && (p == 6u || p == 10u || p == 13u) && gch(a / 4u));
            hold = p == 14u || p == 7u; vel = p == 0u ? 84 : 80; break;   /* (0.6.93: the bar's figure, varied a bar) */
        case CS_POWER: on = p == 0u || (p == 8u && (b & 1u) && gch(60)); hold = p == 8u ? 5 : 7; vel = 96; break;   /* (0.6.93: a push every bar) */
        case CS_DRONE: on = i == 0u; hold = (int)len - 1; vel = 70; break;
        case CS_SPARSE: on = pp == (cl > off ? off : 0u) && (i == off || gch(40 + a / 3u)); hold = sh ? (int)sh : (int)cl - 1; vel = 76; break;
        case CS_BROKEN: on = brk[p]; vel = p ? 80 : 92; break;
        default: on = ((0xDB6Du >> p) & 1u) && gch(70 + a / 4u); vel = p % 4u ? 78 : 96; break;   /* CS_TRANCE */
        }
        if (!on || !gch(style == CS_HOLD || style == CS_SWELL || style == CS_DRONE || style == CS_SPARSE ? 100 : 70 + a * 3u / 10u)) continue;
        if (gci(i) != last || !cnt || style == CS_HOLD || style == CS_SWELL || style == CS_SPARSE) {
            cnt = gchord_at(i, 48, 79, n, gs.vo, &gs.nvo, mode, rootless);
            last = gci(i);
        } else {
            uint32_t j;
            for (j = 0; j < gs.nvo; j++) n[j] = gs.vo[j];
            cnt = gs.nvo;
        }
        if (hold > 0 && pp + (uint32_t)hold >= cl && style != CS_DRONE) hold = (int)(cl - pp) - 1;   /* (held to its chord's end) */
        if (gs.human) vel += grr(-(int32_t)gs.human / 12, (int32_t)gs.human / 12);
        gnote(s, n, cnt, vel, 0);
        if (hold > 0) dhold(t, i, (uint32_t)hold, len);
    }
}

/* ----------------------------------------------------------------------------------------------------- arp --- */
static void gen_arp(track_t *t, uint32_t len)
{
    const garp_t *ap;
    uint32_t i, k = 0, idx = 0, a = gs.amt[GP_ARP], no = 0, last = 0xFFFFu, cnt = 0, rate, hole = 0, gh = 0, tie = 0;
    int32_t c[4], n[1];
    gseed(GS_ARP);
    ap = &ARP[gch(25) ? AP_PEDAL + gr() % 3u : gs.g->arp[gch(70) ? 0 : 1]];   /* (0.9.17) now and then a pedal, broken
                                                         * thirds, a zigzag */
    rate = ap->rate;
    if (rate == 1u && (a < 35u || (gs.energy < 34u && gch(50)))) rate = 2;   /* (0.6.93) a small amount: eighths */
    gs.navo = 0;
    for (no = 0; no < 8u && ap->ord[no] >= 0; no++) {}
    for (i = 0; i < 16u; i++) {                         /* (0.9.17) the holes (space), the ghosts and the held notes a
                                                         * figure of the bar, kept bar after bar (the fourth bar a little
                                                         * its own): until 0.9.16 thrown every step, a bar like no other */
        hole |= (uint32_t)(gr() % 100u >= 20u + a * 3u / 4u && i % 4u) << i;
        gh |= (uint32_t)(gch(18) && i % 4u) << i;
        tie |= (uint32_t)gch(10) << i;
    }
    for (i = 0; i < len; i++) {
        uint32_t j, p = (i / rate) % 16u;
        int32_t o;
        if (i % rate) continue;
        idx = i / rate;
        if (!((ap->mask >> (idx % 16u)) & 1u)) { k++; continue; }
        if (((hole >> p) & 1u) != (i / 16u % 4u == 3u && p % 4u == 2u && gch(40))) { k++; continue; }
        if (gci(i) != last || !cnt) {
            cnt = gchord_at(i, 50, 74, c, gs.avo, &gs.navo, gvo_mode() == VO_PLANE ? VO_PLANE : VO_CLOSE, 0);
            last = gci(i);
            if (gchord_starts(i)) k = 0;                /* (0.8.3: each chord's figure from its start) */
        } else {
            for (j = 0; j < gs.navo; j++) c[j] = gs.avo[j];
            cnt = gs.navo;
        }
        o = ap->ord[k % no];
        j = (uint32_t)(o & 3) % cnt;
        n[0] = c[j] + (o >= 4 ? 12 : 0);
        while (n[0] > 79) n[0] -= 12;
        while (n[0] < 48) n[0] += 12;
        gnote(&t->step[i], n, 1, (gh >> p) & 1u ? 54 : idx % 4u == 0u || k % no == 0u ? 92 : 78, 0);
        if ((tie >> p) & 1u) dhold(t, i, rate, len);
        if (gs.complex > 50u && gch(6)) step_set_ratchet(&t->step[i], 2);
        k++;
    }
    t->p[P_SGATE] = (int16_t)clamp((int32_t)ap->gate + grr(-8, 8), 10, 127);
}

/* ---------------------------------------------------------------------------------------------------- lead --- */
/* (0.8.3) the lead composed: a line of notes as degrees of the mode (from the lead's tonic), written once polished.
 * The rules every style keeps: a chord tone on the strong steps (the beats), the lead's degrees (the genre's
 * pentatonic where it sings one), inside a tenth or so, a leap past a fourth followed by a step back, never more than
 * an octave, the phrase ending on a stable degree where it cadences, the tones a borrowed or secondary chord moves
 * followed (b7 to the leading tone over the minor key's V). MOTIF and HOOK: a one-bar motif (a rhythm cell and a
 * contour of steps), developed over the phrase by a template (a period: antecedent ending open on the 2nd or 5th,
 * consequent closing on the tonic; a sentence: the motif, its sequence, a continuation climbing to the climax two thirds
 * in, the cadence; A A B A; call and response; the techno hook A A A A') and one operator a varied bar */
#define GL_MAX 48u
typedef struct { uint8_t at, len, vel, fl, lock; int8_t d, chrom; } gln_t;
typedef struct { gln_t n[GL_MAX]; uint32_t k; int32_t tn, dlo, dhi; } gline_t;
static int gl_ct(int32_t d, uint32_t at) { return (int)((gchord_pcs(at) >> gpc(d)) & 1u); }
static int gl_pal(int32_t d) { return (int)((gs.pal >> (uint32_t)(((d % 7) + 7) % 7)) & 1u); }
static int32_t gl_pitch(const gline_t *L, int32_t d) { return gnd(L->tn, d); }
/* the chord tone at step at nearest degree d (the lead's degrees first, dir's side first on a tie), inside the window */
static int32_t gl_near(const gline_t *L, int32_t d, uint32_t at, int dir)
{
    int32_t k, best = d, bs = 99;
    for (k = 0; k <= 4; k++) {
        int32_t sgn, e;
        for (sgn = 0; sgn < 2; sgn++) {
            e = d + ((sgn == 0) == (dir >= 0) ? k : -k);
            if (e < L->dlo || e > L->dhi || !gl_ct(e, at)) continue;
            if (k * 2 + !gl_pal(e) < bs) { bs = k * 2 + !gl_pal(e); best = e; }
        }
    }
    return best;
}
static int32_t gl_fold(const gline_t *L, int32_t d)     /* into the window by octaves */
{
    while (d > L->dhi) d -= 7;
    while (d < L->dlo) d += 7;
    return d;
}
static void gl_add(gline_t *L, uint32_t at, int32_t d, uint32_t vel, uint32_t lock)
{
    gln_t *x;
    if (L->k >= GL_MAX) return;
    if (L->k && L->n[L->k - 1u].at >= at) return;       /* (in time order, one a step) */
    x = &L->n[L->k++];
    x->at = (uint8_t)at; x->d = (int8_t)gl_fold(L, d); x->vel = (uint8_t)vel; x->lock = (uint8_t)lock;
    x->fl = 0; x->len = 0; x->chrom = 0;
}
/* the cadence: the last note of a phrase on the tonic (a full close: else the third, the fifth, the nearest chord tone)
 * or open (a half close: the 2nd or the 5th, else the third), the octave nearest the note before */
static int32_t gl_cad(const gline_t *L, int32_t d, uint32_t at, int full)
{
    static const int8_t FULL[3] = {0, 2, 4}, HALF[3] = {1, 4, 2};
    const int8_t *T = full ? FULL : HALF;
    int32_t k, best = 0x7FFF, bo = 99, ref = L->k ? L->n[L->k - 1u].d : d;   /* (reached from the line's last note:
                                                         * the stable degree nearest it, the tonic first on a near tie) */
    for (k = 0; k < 3; k++) {
        int32_t e;
        for (e = T[k] - 7; e <= T[k] + 14; e += 7) {
            int32_t dd = (e - ref < 0 ? ref - e : e - ref) * 3 + (e - d < 0 ? d - e : e - d) + k * 2;
            if (e >= L->dlo && e <= L->dhi && gl_ct(e, at) && dd < best) { best = dd; bo = e; }
        }
    }
    return bo < 99 ? bo : gl_near(L, d, at, 0);
}
/* the line polished and written: the octave nearest the last note past a 9th; a leap past a fourth followed by a step
 * back (a third where the strong step wants a chord tone); a borrowed or secondary chord's moved tones followed; each
 * note held to the next (a breath before it, more of one at low energy); the slides now and then */
static int gl_clash(int32_t d, uint32_t at)              /* a minor ninth or a tritone over the chord's root (the bass's) */
{
    uint32_t iv = (gpc(d) + 12u - gchord_root_pc(at)) % 12u;
    return (iv == 1u || iv == 6u) && !gl_ct(d, at);
}
static void gl_write(track_t *t, gline_t *L, uint32_t len, uint32_t legato)
{
    uint32_t i;
    for (i = 0; i < L->k; i++) {                        /* no minor ninth, no tritone over the root: a step aside, a
                                                         * chord tone where one is a step away */
        gln_t *x = &L->n[i];
        int32_t dn = x->d - 1, up = x->d + 1;
        int okd, oku;
        if (!gl_clash(x->d, x->at)) continue;
        okd = !gl_clash(dn, x->at) && dn >= L->dlo; oku = !gl_clash(up, x->at) && up <= L->dhi;
        if (okd && (!oku || gl_ct(dn, x->at) || !gl_ct(up, x->at))) x->d = (int8_t)dn;
        else if (oku) x->d = (int8_t)up;
    }
    for (i = 1; i + 1u < L->k; i++) {                   /* the weak notes between two others: passing and neighbour
                                                         * tones (the smoothest of the note, a step up, a step down) */
        gln_t *x = &L->n[i];
        int32_t pv = gl_pitch(L, L->n[i - 1u].d), nv = gl_pitch(L, L->n[i + 1u].d), k, best = x->d, bc = 0x7FFF;
        if (x->at % 8u == 0u || x->lock) continue;
        {   /* (only where the line skips: a step in and a step out are left as they are) */
            int32_t p0 = gl_pitch(L, x->d), a1 = p0 - pv, a2 = nv - p0;
            if (a1 < 0) a1 = -a1;
            if (a2 < 0) a2 = -a2;
            if (a1 <= 2 && a2 <= 2 && (a1 || a2)) continue;
        }
        for (k = -1; k <= 1; k++) {
            int32_t d = x->d + k, p = gl_pitch(L, d), c;
            if (d < L->dlo || d > L->dhi || gl_clash(d, x->at)) continue;
            c = (p > pv ? p - pv : pv - p) + (nv > p ? nv - p : p - nv) + (k ? 2 : 0) + (gl_pal(d) ? 0 : 4) +
                (d == L->n[i - 1u].d ? 5 : 0) + (gl_ct(d, x->at) ? 0 : x->at % 4u ? 1 : 3);   /* (beats 2 and 4: a
                                                         * passing note only where it makes the line move by steps) */
            if (c < bc) { bc = c; best = d; }
        }
        x->d = (int8_t)best;
    }
    for (i = 0; i < L->k; i++) {                        /* no avoid note held a beat or more (the 4th over a major
                                                         * third, b6 over the fifth, b9 over the root) */
        gln_t *x = &L->n[i];
        uint32_t nxt = i + 1u < L->k ? L->n[i + 1u].at : len, dur = x->len ? x->len : nxt - x->at;
        const gch_t *c = gchord(x->at);
        int sus3 = (c->q == Q_SUS2 || c->q == Q_SUS4) && gpc(x->d) == (uint32_t)gtone(c, 2, 12) % 12u;   /* (a suspension's
                                                         * third: against its 4th) */
        if (dur >= 4u && !x->lock && !gl_ct(x->d, x->at) && (sus3 || ((gchord_pcs(x->at) >> ((gpc(x->d) + 11u) % 12u)) & 1u)))
            x->d = (int8_t)gl_near(L, x->d, x->at, i ? (L->n[i - 1u].d > x->d ? 1 : -1) : 0);   /* (a semitone over a chord
                                                         * tone, held: down onto it, or the nearest) */
    }
    for (i = 1; i < L->k; i++) {                        /* never past an octave */
        gln_t *x = &L->n[i], *p = &L->n[i - 1u];
        int32_t iv = gl_pitch(L, x->d) - gl_pitch(L, p->d);
        if (iv > 12 && x->d - 7 >= L->dlo - 2) x->d = (int8_t)(x->d - 7);
        else if (iv < -12 && x->d + 7 <= L->dhi + 2) x->d = (int8_t)(x->d + 7);
    }
    for (i = 1; i + 1u < L->k; i++) {                   /* a leap past a fourth: the next note a step back (a third
                                                         * where the strong step wants a chord tone) */
        gln_t *x = &L->n[i], *p = &L->n[i - 1u], *nx = &L->n[i + 1u];
        int32_t iv = gl_pitch(L, x->d) - gl_pitch(L, p->d), sg = iv > 0 ? 1 : -1, a = iv < 0 ? -iv : iv, nv, b;
        if (a <= 5 || nx->lock) continue;
        nv = gl_pitch(L, nx->d) - gl_pitch(L, x->d);
        b = nv < 0 ? -nv : nv;
        if (b && b <= 2 && (nv > 0) != (iv > 0)) continue;   /* (already back by a step) */
        if ((nx->at % 16u || gl_ct(x->d - sg, nx->at)) && !gl_clash(x->d - sg, nx->at)) nx->d = (int8_t)(x->d - sg);   /* (on
                                                         * beat 3 an appoggiatura too; on the bar's one a chord tone) */
        else if (gl_ct(x->d - 2 * sg, nx->at)) nx->d = (int8_t)(x->d - 2 * sg);
    }
    for (i = 0; i < L->k; i++) {                        /* a coloured chord's moved tones: the line follows them */
        gln_t *x = &L->n[i];
        const gch_t *c = gchord(x->at);
        uint32_t s;
        if (!c->alt) continue;
        for (s = 0; s <= 6u; s += 2u) {
            int32_t al = galt(c, (int32_t)s);
            uint32_t ap = (uint32_t)gtone(c, (int32_t)s, 12) % 12u;
            if (al && (gpc(x->d) + 12u + (uint32_t)al) % 12u == ap && ((gpcm(c) >> ap) & 1u)) { x->chrom = (int8_t)al; break; }
        }
    }
    for (i = 0; i < L->k; i++) {
        gln_t *x = &L->n[i];
        uint32_t nxt = i + 1u < L->k ? L->n[i + 1u].at : len + L->n[0].at, gap, h;
        int32_t n[1];
        if (x->at >= len) break;
        n[0] = gl_pitch(L, x->d) + x->chrom;
        gnote(&t->step[x->at], n, 1, x->vel, (x->fl & 1u) ? SF_SLIDE : 0u);
        gap = nxt - x->at;
        h = x->len ? x->len : gap > legato ? gap - legato : 0u;
        if (h + x->at >= len) h = len - x->at - 1u;
        if (h) dhold(t, x->at, h, len);
    }
}
/* the motif's rhythm cells: figures that hold together (a long note and two short, a tresillo, a pickup into three, a
 * dotted push ..) */
static const char *const GL_CELL[16] = {"x..x..x...x.....", "x.x.x...x.x.....", "x...x.x.x.......", "..x...x...x...x.",
                                        "x..x.x..x..x.x..", "x.......x.x.x...", "x...x...x...x...", "x.x...x.x...x...",
                                        "..x.x...x.x.....", "x..x..x..x..x...", "x.....x...x.x...", "x...x.x.......x.",
                                        "x..x...x..x.....", "..x..x..x.x.....", "x.x..x...x..x...", "x..x.x...x.x..x."};   /* (0.9.17:
                                                         * the last four syncopated: off sixteenths, pushes) */
enum { LB_M, LB_V, LB_R, LB_C, LB_REST };               /* a bar of the phrase: the motif, varied, the answer, the
                                                         * continuation, a rest */
static void gen_lead(track_t *t, uint32_t len)
{
    const ggenre_t *g = gs.g;
    uint32_t i, j, a = gs.amt[GP_LEAD], bars = (len + 15u) / 16u, style = g->lead, fam = HXF(gs.hx), legato = gs.energy < 34u ? 4u : 2u;
    gline_t L;
    gseed(GS_LEAD);
    if (style == LD_NONE) return;
    L.k = 0;
    L.tn = 55 + ((gs.root - 55) % 12 + 12) % 12;        /* the lead's tonic (degree 0): G3 .. F#4 */
    {   /* its window, the same in every key: Bb3 .. E5 (a motif, a hook), lower for an ostinato and long notes, higher
         * for Part's line */
        int32_t lo = style == LD_OSTINATO ? 55 : style == LD_SPARSE ? 56 : style == LD_TINTI ? 60 : 58, hi = lo + 17;
        if (style == LD_OSTINATO) hi = 72;
        for (L.dlo = -7; gnd(L.tn, L.dlo) < lo; L.dlo++) {}
        for (L.dhi = L.dlo; gnd(L.tn, L.dhi + 1) <= hi; L.dhi++) {}
    }
    if (style == LD_OSTINATO) {                         /* a cell of two to four notes (repeats welcome) on an euclid, the
                                                         * chord's tones on the beats, its last note lifted on the third bar */
        int8_t cl[4];
        uint32_t k = (uint32_t)grr(3, 4) + (gs.energy > 66u), rot = (uint32_t)grr(0, 3), nc = (uint32_t)grr(2, 4), q = 0, bre = 0, keep = 0xFFFFu;
        int32_t d = gl_near(&L, grr(0, 4), 0, 1);
        for (j = 0; j < nc; j++) {
            static const uint8_t W[5] = {25, 45, 20, 0, 10};   /* (a repeat, a step, a third, -, a fourth) */
            uint32_t m = gpickw(W, 5);
            if (j + 1u == nc && !m && cl[0] == d && (j < 2u || cl[1] == d)) m = 1;   /* (two notes at least) */
            cl[j] = (int8_t)d;
            d += (gch(50) ? 1 : -1) * (int32_t)m;
            if (d < L.dlo + 1 || d > L.dhi - 2) d -= 2 * (d > L.dhi - 2 ? (int32_t)m : -(int32_t)m);   /* (inside, off the
                                                         * window's edges: room for the chords' moves) */
        }
        for (j = 0; j < 16u; j++) if (j % 4u && gr() % 100u >= 50u + a / 2u) keep &= ~(1u << j);   /* (the same holes a bar) */
        for (i = 0; i < len; i++) {
            uint32_t b = i / 16u;
            int32_t dd, sh = (int32_t)gchord(i)->deg - (int32_t)gchord(0)->deg;
            if (i % 16u == 0u) bre = b % 4u == 3u && gch(50);   /* (the fourth bar: a breath, its second half) */
            if (!euclid(i % 16u, k, 16, rot)) continue;
            if (bre && i % 16u >= 8u) continue;
            if (!((keep >> (i % 16u)) & 1u)) continue;
            while (sh > 3) sh -= 7;
            while (sh < -3) sh += 7;
            dd = cl[q % nc] + sh + (b % 4u == 2u && q % nc == nc - 1u ? 1 : 0);
            if (i % 4u == 0u || !gl_pal(dd)) dd = gl_near(&L, dd, i, 0);
            gl_add(&L, i, dd, q % nc == 0u ? 98 : 82, 0);
            if (gch(12) && L.k) L.n[L.k - 1u].fl = 1;
            q++;
        }
        gl_write(t, &L, len, 1);
        return;
    }
    if (style == LD_MECH) {                             /* a machine's figure on an euclid, moved with the chord */
        static const int8_t MT[4][8] = {{0, 1, 2, 1, 0, 2, 4, 2}, {4, 4, 2, 1, 2, 2, 0, -1}, {0, 0, 4, 3, 2, 1, 2, 0}, {7, 6, 4, 4, 2, 4, 5, 4}};
        const int8_t *mt = MT[gr() % 4u];
        uint32_t k = (uint32_t)grr(4, 6) + (gs.energy > 66u), rot = (uint32_t)grr(0, 3), idx, q;
        int32_t oo = 0, o, best = 99;
        for (o = -7; o <= 7; o += 7) {                  /* (the figure's octave: the most of it inside the window) */
            int32_t c = 0;
            for (q = 0; q < 8u; q++) c += mt[q] + o < L.dlo || mt[q] + o > L.dhi;
            if (c < best) { best = c; oo = o; }
        }
        for (i = 0; i < len; i++) {
            int32_t dd, sh;
            if (!euclid(i % 16u, k, 16, rot)) continue;
            for (q = 0, idx = 0; q < i % 16u; q++) idx += euclid(q, k, 16, rot);
            sh = (int32_t)gchord(i - i % 16u)->deg - (int32_t)gchord(0)->deg;
            while (sh > 3) sh -= 7;
            while (sh < -3) sh += 7;
            dd = mt[idx % 8u] + sh + oo;
            if (i % 4u == 0u || !gl_pal(dd)) dd = gl_near(&L, dd, i, 0);
            gl_add(&L, i, dd, 92, 0);
        }
        gl_write(t, &L, len, 1);
        return;
    }
    if (style == LD_SPARSE || style == LD_TINTI) {      /* long notes (SPARSE: a guide-tone line, each the chord tone
                                                         * nearest the last, now and then a short figure stepping into it;
                                                         * TINTI: Part's line, stepwise, a chord tone on each long note) */
        int32_t d = gl_near(&L, style == LD_TINTI ? grr(2, 5) : 2, 0, 1), dir = gch(50) ? -1 : 1;
        uint32_t fig = style == LD_SPARSE && gch(55), off = style == LD_SPARSE && gch(40) ? 4u : 0u, nlong = 0;
        for (i = 0; i < len; i += 8u) {
            uint32_t b = i / 16u, at = i + off, hold, last = i + 8u >= len;
            if (at >= len) break;
            if (style == LD_SPARSE && ((i % 16u && gr() % 100u >= a) || (b % 2u == 1u && gch(40))) && !last) continue;
            if (style == LD_SPARSE && nlong) {
                int32_t e, k2;                          /* (moving on: the next chord tone that way, a step or a
                                                         * third; the same note only now and then) */
                if (d + 2 * dir < L.dlo || d + 2 * dir > L.dhi) dir = -dir;
                for (k2 = 1, e = d; k2 <= 3; k2++) if (gl_ct(d + dir * k2, at)) { e = d + dir * k2; break; }
                if (e == d || (gl_ct(d, at) && gch(15))) e = gl_near(&L, d, at, dir);
                d = e;
                if (gch(35)) dir = -dir;
            } else if (style == LD_SPARSE) {
                d = gl_near(&L, d, at, 1);              /* (the first: a chord tone near the third) */
            } else if (i % 16u == 0u) {                 /* (TINTI: the bar's long note a chord tone a step or a third
                                                         * on; its second a step on, passing) */
                int32_t e = d + dir;
                if (e < L.dlo + 1 || e > L.dhi - 1) { dir = -dir; e = d + dir; }
                d = gl_ct(e, at) ? e : gl_ct(e + dir, at) ? e + dir : gl_near(&L, e, at, dir);
            } else {
                at = i + 2u;                            /* (off the beat: a passing note) */
                d += dir;
                if (d < L.dlo || d > L.dhi) { dir = -dir; d += 2 * dir; }
            }
            if (last) d = gl_cad(&L, d, at, 1);         /* (the loop closes on the tonic) */
            hold = style == LD_TINTI ? 6u : 12u - (gs.energy > 66u ? 4u : 0u) - off;
            if (fig && gch(60) && nlong) {              /* the figure: one or two short notes stepping into the long one */
                uint32_t q, nf = (uint32_t)grr(1, 2);
                int32_t s = gch(50) ? 1 : -1;
                for (q = 0; q < nf && at + q * 2u + 2u < len; q++) gl_add(&L, at + q * 2u, d + s * (int32_t)(nf - q), 76, 0);
                at += nf * 2u;
                hold = hold > nf * 2u ? hold - nf * 2u : 2u;
            }
            if (at >= len) break;
            gl_add(&L, at, d, 84, last);
            if (L.k) L.n[L.k - 1u].len = (uint8_t)hold;
            nlong++;
        }
        gl_write(t, &L, len, 2);
        return;
    }
    {   /* MOTIF, HOOK */
        static const uint8_t TPL[6][4] = {{LB_M, LB_V, LB_M, LB_V},    /* a period: open, closed */
                                          {LB_M, LB_M, LB_C, LB_V},    /* a sentence */
                                          {LB_M, LB_M, LB_R, LB_V},    /* A A B A' */
                                          {LB_M, LB_M, LB_M, LB_V},    /* the hook: A A A A' */
                                          {LB_M, LB_R, LB_M, LB_R},    /* call and response */
                                          {LB_M, LB_REST, LB_M, LB_V}};/* the dub's: space */
        static const int8_t ARCH[6][4] = {{0, 0, 1, 0}, {0, 0, 2, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}};
        uint8_t at[8], used[16] = {0};
        int8_t mo[8];
        uint32_t k = 3u + gs.complex / 40u + (a > 60u), nc = 0, tpl, op = gr() % 6u, ct = gr() % 4u;   /* (op: the varied
                                                         * bar's: 0 TRUNC, 1 RETRO, 2 END moved, 3 ORN, 4 AUG, 5 (0.9.17)
                                                         * LATE: its notes an eighth late, syncopated) */
        int32_t anchor, d = 0, pv = 0, base0;
        const char *cell = GL_CELL[gr() % 16u];
        if (a < 35u && k > 3u) k--;
        if (k > 6u) k = 6u;
        tpl = style == LD_HOOK ? (gch(65) ? 4u : 2u) :
              fam == HF_LOOP ? (gch(60) ? 3u : 5u) :
              fam == HF_POP ? (gr() % 3u == 0u ? 1u : gch(50) ? 0u : 4u) :
              fam == HF_JAZZ || fam == HF_JAZZY ? (gch(40) ? 1u : gch(50) ? 2u : 0u) : (gch(50) ? 0u : 1u);
        for (i = 0; i < 16u; i++) if (cell[i] == 'x') { used[i] = 1; nc++; }
        while (nc > k) {                                /* (thinned: a weak onset dropped, never the first) */
            uint32_t p = 1u + gr() % 15u;
            if (used[p] && (p % 4u || gch(30))) { used[p] = 0; nc--; }
        }
        k = nc;
        for (j = 0, i = 0; i < 16u; i++) if (used[i]) at[j++] = (uint8_t)i;
        for (j = 0; j < k; j++) {                       /* the contour: steps mostly, a leap turned back by a step, the
                                                         * shape (an arch, falling, rising, a wave) leaning each move */
            if (j) {
                static const uint8_t W[4] = {8, 64, 22, 6};   /* (a repeat, a step, a third, a fourth or fifth) */
                int32_t m = (int32_t)gpickw(W, 4), dir;
                if (!m && !pv) m = 1;                   /* (never two repeats running) */
                if (m == 3) m = gch(60) ? 3 : 4;
                dir = ct == 0u ? (j <= k / 2u ? 1 : -1) : ct == 1u ? (gch(75) ? -1 : 1) : ct == 2u ? (gch(75) ? 1 : -1) : (j & 1u ? 1 : -1);
                if (pv >= 3 || pv <= -3) { m = 1; dir = pv > 0 ? -1 : 1; }   /* (the leap filled) */
                if (d + dir * m > 4 || d + dir * m < -3) dir = -dir;
                pv = dir * m;
                d += pv;
            }
            mo[j] = (int8_t)d;
        }
        {   /* the anchor: the first note a chord tone of the first chord, the motif centred in the window */
            int32_t lo = 0, hi = 0;
            for (j = 0; j < k; j++) { if (mo[j] < lo) lo = mo[j]; if (mo[j] > hi) hi = mo[j]; }
            anchor = gl_near(&L, (L.dlo + L.dhi) / 2 - (lo + hi) / 2 - 1, at[0], 1);
            if (anchor + hi > L.dhi) anchor -= 7;
            if (anchor + lo < L.dlo) anchor += 7;
            base0 = (int32_t)gchord(0)->deg;
        }
        for (i = 0; i < bars; i++) {
            uint32_t bt = bars == 1u ? LB_M : bars == 2u ? (i ? (tpl == 4u ? LB_R : LB_V) : LB_M) : TPL[tpl][i % 4u];
            uint32_t b0 = i * 16u, last = i + 1u == bars, cad = last ? 2u : (bars >= 4u && i % 4u == 1u && (tpl == 0u || tpl == 4u)) ? 1u : 0u;
            int32_t sh = (int32_t)gchord(b0)->deg - base0, arch = bars >= 4u ? ARCH[tpl][i % 4u] : 0, inv = bt == LB_R;
            uint32_t kk = k, vop = bt == LB_V ? op : 99u;
            const gch_t *bc0 = gchord(b0);
            int lit = gch(25);
            while (sh > 3) sh -= 7;
            while (sh < -3) sh += 7;
            if (bt == LB_REST) continue;
            if (i && (bc0->deg == (uint32_t)base0 ? bt != LB_C : (!lit || bt == LB_C))) {   /* (0.8.3) the motif moved to this bar's
                                                         * chord the voice-led way: its first note the chord tone a step
                                                         * (or a common tone) from the line's last, a step higher into the
                                                         * climax; on the first chord again: as it was */
                int32_t first = anchor + mo[0] + arch, pd = L.k ? L.n[L.k - 1u].d : first, c = (L.dlo + L.dhi) / 2;
                int32_t want = arch > 0 ? 2 : pd > c ? -1 : 1;
                sh = gl_near(&L, pd + want, b0, want) - first;
            } else if (i && bc0->deg == (uint32_t)base0) sh = 0;
            if (bt == LB_C && !sh) sh = 1;              /* (the continuation: a sequence up) */
            if (vop == 0u && kk > 2u) kk--;             /* TRUNC: its last note left out */
            if (vop == 4u) {                            /* (AUG: the notes of its first half, two at least) */
                uint32_t q;
                for (q = 0; q < kk && at[q] < 8u; q++) {}
                if (q >= 2u) kk = q; else vop = 99u;
            }
            {   /* the bar's octave: inside the window, its first note nearest the line's last (never a note folded alone) */
                int32_t o, bo = 0, bc = 0x7FFF, pd = L.k ? L.n[L.k - 1u].d : anchor;
                for (o = -7; o <= 7; o += 7) {
                    int32_t cst = 0, e;
                    for (j = 0; j < kk; j++) {
                        e = anchor + (inv ? -mo[j] + 2 * mo[0] : mo[j]) + sh + arch + o;
                        cst += (e < L.dlo || e > L.dhi) * 5;
                    }
                    e = anchor + mo[0] + sh + arch + o - pd;
                    cst += 2 * (e < 0 ? -e : e);
                    if (cst < bc) { bc = cst; bo = o; }
                }
                sh += bo;
            }
            for (j = 0; j < kk; j++) {
                uint32_t pos = b0 + (vop == 4u ? at[j] * 2u : vop == 5u && at[j] + 2u < 16u ? at[j] + 2u : at[j]);   /* AUG: its
                                                         * first half's rhythm doubled; LATE */
                int32_t mj = vop == 1u ? mo[kk - 1u - j] - mo[kk - 1u] + mo[0] : mo[j];   /* RETRO: its notes backwards
                                                         * from its first (the rhythm kept) */
                int32_t dd = anchor + (inv ? -mj + 2 * mo[0] : mj) + sh + arch;
                if (vop == 4u && at[j] >= 8u) break;
                int strong = at[j] % 8u == 0u || j == 0u, dir = j ? (mo[j] > mo[j - 1] ? 1 : -1) : 0;   /* (beats 1 and 3:
                                                         * a chord tone; 2 and 4 one too, or a passing note, below) */
                if (bt == LB_C && at[j] >= 8u) continue;
                if (pos >= len) break;
                if (vop == 2u && j + 1u == kk) dd += gch(50) ? 1 : -1;   /* END moved */
                if (j && (mo[j] - mo[j - 1] >= 3 || mo[j - 1] - mo[j] >= 3)) dir = -dir;   /* (after a leap: the chord tone
                                                         * on its near side, the leap never widened) */
                if (strong && !gl_ct(dd, pos)) dd = gl_near(&L, dd, pos, inv ? -dir : dir);
                else if (!gl_pal(dd)) dd = gl_near(&L, dd, pos, dir);
                if (cad && j + 1u == kk) dd = gl_cad(&L, dd, pos, cad == 2u);
                if (vop == 3u && j + 1u == kk && at[j] >= 2u && (!L.k || L.n[L.k - 1u].at + 1u < pos - 1u))
                    gl_add(&L, pos - 1u, dd + (gch(50) ? 1 : -1), 70, 0);   /* ORN: a neighbour into the last note */
                gl_add(&L, pos, dd, (strong ? 96u : 82u) + (arch > 0 ? 6u : 0u), cad && j + 1u == kk);
                if (gch(8) && L.k) L.n[L.k - 1u].fl = 1;
                if (cad == 2u && j + 1u == kk && L.k) {  /* (the close held, a breath after it) */
                    uint32_t end = b0 + 14u < len ? b0 + 14u : len - 1u;
                    L.n[L.k - 1u].len = (uint8_t)(end > pos ? end - pos : 0u);
                }
            }
            if (bt == LB_C) {                           /* the continuation: the motif's first half twice, the second a
                                                         * step higher (the climax) */
                for (j = 0; j < kk; j++) {
                    uint32_t pos = b0 + 8u + at[j];
                    int32_t dd = anchor + mo[j] + sh + arch + 1;
                    if (at[j] >= 8u) break;
                    if (pos >= len) break;
                    if ((at[j] % 4u == 0u || j == 0u) && !gl_ct(dd, pos)) dd = gl_near(&L, dd, pos, 1);
                    gl_add(&L, pos, dd, at[j] % 4u ? 84u : 98u, 0);
                }
            }
        }
        gl_write(t, &L, len, legato);
    }
}

/* ------------------------------------------------------------------------------------------------- texture --- */
static void gen_texture(track_t *t, uint32_t len)
{
    uint32_t i, ri = gs.g->tex;
    int32_t n[1], lo = ri == SR_DRONE || ri == SR_SUB || ri == SR_NOISE || ri == SR_TEXTURE ? 43 : 55;   /* (an organ, a
                                                         * choir, strings: above the bass) */
    gseed(GS_TEX);
    uint32_t at = gr() % 3u * 4u, hold = gs.g->form == FM_ARC ? 63u : 15u - at;   /* (0.9.17) on the bar, or a beat or two
                                                         * into it; the chord's root, fifth, third or octave */
    for (i = 0; i + at < len; i += 16u) {
        static const int8_t DG[6] = {0, 0, 4, 4, 2, 7};
        const gch_t *c = gchord(i + at);
        if (i && gch(45)) continue;
        n[0] = gtone(c, DG[gr() % 6u], lo);
        if (n[0] > lo + 19) n[0] -= 12;
        gnote(&t->step[i + at], n, 1, 72, 0);
        dhold(t, i + at, hold, len);
    }
}

/* ---------------------------------------------------------------------------------------- the form: parts --- */
static void gen_role(track_t *t, uint32_t k, uint32_t len)   /* a track's part as its role plays it */
{
    uint32_t r = gs.role[k];
    if (!gs.act[r] || (r == RL_TEX && k != gs.trk_of[RL_TEX])) return;
    switch (r) {
    case RL_DRUM: gen_drums(t, len); break;
    case RL_BASS: gen_bass(t, len); break;
    case RL_PAD: gen_pads(t, len); break;
    case RL_ARP: gen_arp(t, len); break;
    case RL_LEAD: gen_lead(t, len); break;
    default: gen_texture(t, len); break;
    }
}

/* ------------------------------------------------------------------------------------------- (0.8.6) EXPLORE --- */
/* EXPLORE (GENRE's first choice, the dice's default): no genre's template. Its genre is thrown, field by field, from
 * everything the tables hold: any tempo from 56 to 200 BPM, any drum map (the procedural IDM's too) and kit with its
 * sounds pulled far from the kit's, any three bass archetypes against any kick rule, any chord play and voicing, any
 * arp, any lead, the recipes a role may take beyond its usual ones (a plucked bass, a bell lead), any space; its key a
 * mode of seven of the SCALE page (Phrygian, Lydian, harmonic and melodic minor, Locrian likeliest), the lead's degrees
 * a pentatonic, a hexatonic or a gapped set over it; its harmony any family with any of the colours (secondary
 * dominants, mixture, the raised dominant, chromatic approaches). Then what no genre does: a progression of one to four
 * chords on any degrees in any order (non-functional: a chord a triad the mode takes, any quality, now and then a
 * borrowed, secondary or flat-side chord: the out-of-key moves), its chords 8 to 48 steps long and the loop 8 to 64
 * (odd metres: 3/4, 5/4, 7/8 ..); each track its own loop and DIV (1/8, 1/32, 8T, 16T: polyrhythm), any engine on any
 * role (ANIMAL, VOICE singing words, FM6 twice at most as the genres, ANIMAL and VOICE twice at most), DRUM-X's octaves
 * per sound on the steps (x2 x4 x8, SHORT GHOST FLAM), hits off the grid, step components scattered (RAND OCT BEND
 * ECHO PULSE WALK CLIMB ARP TONAL JUMP REV, some every other loop), PLAYHEADS, MUTATE, the delay's pitch and spray,
 * any reverb. What it keeps: every note in the key the SCALE page shows but the colours' (the CHORD page as the chords
 * are), two melodic voices at least, the genres' levels, the voice and engine budgets. A seed is a piece (determinism
 * as every genre's); the genres' pieces are untouched by it (their streams, their tables) */
/* the progression: one to four chords on any degrees (a move every chord), each a major or minor triad of the mode
 * (or coloured: the raised, a secondary dominant, the parallel mode's, the flat side's), any quality but the rootless */
static void gx_prog(void)
{
    static const uint8_t QW[Q_N] = {20, 14, 8, 8, 8, 8, 6, 6, 6, 4, 6, 0}, FL[5] = {0, F_MAJ, F_DOM, F_PAR, F_FLAT}, FW[5] = {58, 10, 12, 10, 10};
    uint32_t n = gch(12) ? 1u : (uint32_t)grr(2, 4), k, tries, d;   /* (0.9.13: one chord now and then, was one in four) */
    gs.pn = 0;
    for (k = 0; k < n; k++)
        for (tries = 0; tries < 12u; tries++) {
            gch_t c = {0, 0, (uint8_t)(gr() % 7u), 0, 0};
            uint32_t f = gch(gx.w) ? FL[gpickw(FW, 5)] : 0u;   /* (0.9.13: less wild, more of the mode's own) */
            if (gs.pn && c.deg == gs.pdeg[gs.pn - 1u] && tries < 10u) continue;
            if (f == F_DOM ? !(gs.hx & HX_SEC) : f == F_MAJ ? !(gs.hx & HX_RAISE) : f && !(gs.hx & HX_BOR)) f = 0;   /* (the
                                                         * colours its harmony took: gx_genre) */
            if (f && (!gcolour(&c, f) || !gtriad_ok(&c))) f = 0;
            if (!f) { c.alt = 0; if (!gtriad_ok(&c)) continue; }
            gs.pdeg[gs.pn] = c.deg;
            gs.pq[gs.pn] = (uint8_t)(gpickw(QW, Q_N) | f);
            gs.pn++;
            break;
        }
    for (d = 0; !gs.pn && d < 7u; d++) {                /* (none came: the mode's first plain triad) */
        gch_t c = {0, 0, (uint8_t)d, 0, 0};
        if (gtriad_ok(&c)) { gs.pdeg[0] = (uint8_t)d; gs.pq[0] = Q_TRI; gs.pn = 1; }
    }
    if (!gs.pn) { gs.pdeg[0] = 0; gs.pq[0] = Q_TRI; gs.pn = 1; }
}

/* --------------------------------------------------------------------------------------------- the piece --- */
static int8_t dice_force_energy = -1;                   /* (a film's script, the renders: this energy) */
/* (0.9.17) the piece's choices after its genre (gen_make's, from the GS_PICK stream: the same calls in the same order):
 * the key, the energy and the amounts, the progression, the loop, the plan, the bass's archetype. SEQ + SELECT's too
 * (dice_seq: a part where no piece of the generator plays) */
static void gen_pick(void)
{
    const ggenre_t *g = gs.g;
    uint32_t k, pr, steps;
    gs.root = (int16_t)grr(0, 11);
    {   /* (0.8.3) the key: always a mode of seven, so the CHORD page, the chords, the arp and the lead stand on it; a
         * genre's pentatonic or blues is its lead's palette over the mode that holds it (dorian where the genre is
         * jazzy, aeolian else; major for the major pentatonic) */
        uint32_t req = g->scale[gr() % 4u], m, d, c, cnt = 0;
        gs.hx = g->hx; gs.pal = 0x7Fu;
        if (req == SC_MPEN || req == SC_BLUE) { gs.pal = 0x5Du; req = HXF(g->hx) == HF_JAZZY ? SC_DOR : SC_MIN; }
        else if (req == SC_PEN) { gs.pal = 0x37u; req = SC_MAJ; }
        if (req < sizeof SCALE_MASK / sizeof SCALE_MASK[0]) for (c = 0; c < 12u; c++) cnt += (SCALE_MASK[req] >> c) & 1u;
        if (cnt != 7u || (req == 10u && !gx.on)) req = SC_MIN;   /* (LOC, the symmetric scales: never a key of the
                                                         * generator; 0.8.6: LOC EXPLORE's) */
        gs.scale = (int16_t)req;
        m = SCALE_MASK[req];
        for (d = 0, c = 0; c < 12u && d < 7u; c++) if ((m >> c) & 1u) gs.sc[d++] = (uint8_t)c;
        if (gx.on) gs.pal = GX_PAL[gr() % NELEM(GX_PAL)];
    }
    gs.energy = dice_force_energy >= 0 ? (uint32_t)dice_force_energy * 50u : gp.energy;
    gs.complex = gp.complex;
    if (gs.mutant) gs.complex = gs.complex + 20u > 100u ? 100u : gs.complex + 20u;   /* (a mutant: more going on) */
    if (gx.on) gs.complex = (uint32_t)clamp((int32_t)gs.complex + grr(10, 40) * (int32_t)gx.w / 100, 0, 100);   /* (EXPLORE:
                                                         * more still; 0.9.13: as much more as COMPLEX) */
    gs.human = (uint32_t)gp.human * (g->human + 30u) / 100u;
    gs.swing = gp.swing == GA_AUTO ? g->swing : gp.swing;
    for (k = 0; k < GP_N; k++) {
        uint32_t a = gp.amt[k] == GA_AUTO ? g->amt[k] : gp.amt[k];
        if (gp.amt[k] == GA_AUTO && a) a = (uint32_t)clamp((int32_t)a + ((int32_t)gs.energy - 50) / 2, 10, 100);
        gs.amt[k] = a;
    }
    pr = gr() % 3u;
    gs.vm = g->voicing;
    if (gs.complex > 70u && gs.vm == VM_PLAIN && gch(40)) gs.vm = VM_RICH;
    if (gx.on) gx_prog();                               /* (0.8.6) EXPLORE: no genre's progression */
    else {   /* (0.8.3) the progression: the genre's one in three, its next one where this mode would make a chord of it
         * diminished or borrow where the genre does not (gprog_ok), else the mode's own two-chord loop */
        const gprog_t *p = 0;
        uint32_t t;
        for (t = 0; t < 3u && !p; t++) if (gprog_ok(&PROG[g->prog[(pr + t) % 3u]])) p = &PROG[g->prog[(pr + t) % 3u]];
        if (p && p->n < 2u && gch(85)) {                /* (0.9.13) a progression far more often than a pedal: the genre's
                                                         * next one of two chords or more, else the mode's own loop below */
            const gprog_t *q = 0;
            for (t = 1; t < 3u && !q; t++) if (PROG[g->prog[(pr + t) % 3u]].n >= 2u && gprog_ok(&PROG[g->prog[(pr + t) % 3u]])) q = &PROG[g->prog[(pr + t) % 3u]];
            p = q;
        }
        if (!p) {
            p = &PROG[gminor() ? (gs.sc[1] == 1u ? PR_PHRY : gs.sc[6] == 11u ? PR_I_IV : PR_I_VII) : gs.sc[3] == 6u ? PR_I_II : PR_I_IV];
            if (!gprog_ok(p)) p = &PROG[PR_ONE];
        }
        gs.pn = p->n;
        for (k = 0; k < gs.pn; k++) {                   /* the qualities as the voicing mode wants them (a coloured chord
                                                         * keeps its own) */
            uint32_t qq = QQ(p->q[k]), f = QF(p->q[k]);
            switch (f ? (gs.vm == VM_POWER ? VM_POWER : VM_PAD) : gs.vm) {
            case VM_PLAIN: qq = Q_TRI; break;
            case VM_RICH: if (qq == Q_TRI) qq = gch(50) ? Q_7 : gch(50) ? Q_ADD9 : Q_9; break;
            case VM_SUS: qq = gch(50) ? Q_SUS4 : gch(50) ? Q_SUS2 : Q_7NO5; break;
            case VM_QUART: qq = gch(70) ? Q_QUART : Q_SUS4; break;
            case VM_POWER: qq = Q_POWER; break;
            default: break;                             /* PAD, PLANE: as written */
            }
            gs.pdeg[k] = (uint8_t)p->deg[k];
            gs.pq[k] = (uint8_t)(qq | f);
        }
    }
    gs.cst = 16u * g->cbars;
    if (gx.on) {                                        /* (0.8.6) EXPLORE: a chord 8 .. 48 steps, odd metres */
        static const uint8_t CST[8] = {8, 12, 16, 16, 20, 24, 32, 48};
        gs.cst = CST[gch(gx.w) ? gr() % 8u : gch(70) ? 2u : 6u];   /* (0.9.13: less wild, a bar or two) */
    }
    if (gs.cst * gs.pn > NSTEP) gs.cst = NSTEP / gs.pn;
    steps = gs.cst * gs.pn;
    if (gx.on) {                                        /* (the loop 8 .. 64: the chords', or beats of its own) */
        if (gxw(35)) steps = (uint32_t)grr(2, 16) * 4u;
        if (steps < 8u) steps = 8u;
    } else {
        if (steps < 16u) steps = 16u;
        if (gs.complex > 50u && steps < 64u && gch(50)) steps = 64;   /* (four bars: fills, variations, a fourth-bar
                                                         * pickup) */
    }
    gs.len = steps;
    gplan(0);
    gs.ba = g->bass[gr() % 3u];
    if (gs.amt[GP_BASS] > 70u && gch(30)) gs.ba = g->bass[0];
}
/* (0.6.67; 0.9.17 the generator's) SEQ + SELECT: the selected track's sequence diced as GEN writes its part, a new
 * stream each press (the random numbers, the ticks in them). Where a piece of the generator plays in the track's key,
 * on its harmony (its plan, its genre, the track's role in it): the part fits the others. Else a piece's choices made
 * up for it (the last genre, or any; the track's own key where it is a mode of seven): the drums on a DRUM track, else
 * the role its steps sound like (low: the bass, chords: the chords, else a lead or an arp). Until 0.9.16 song_dice.c's
 * own parts: a random genre's progression against the song's (its lead's strong steps on the chords' tones 58 % of the
 * time, GEN's 90 %). The sound, the mix and the automation stay. Its message */
static uint32_t dsq_last[NTRK];                         /* (each track's last diced sequence) */
static const char *dice_seq(track_t *t)
{
    static const char *const RN[RL_N] = {"SEQ DICED: DRUMS", "SEQ DICED: BASS", "SEQ DICED: PAD", "SEQ DICED: LEAD",
                                         "SEQ DICED: ARP", "SEQ DICED: TEXTURE"};
    uint32_t k = trk_index(t) % NTRK, r, i, len, lo = 0, cnt = 0, chord = 0;
    uint16_t s0 = gp.seed;
    for (i = 0; i < NSTEP; i++)                         /* (what it plays now: its register, its chords) */
        if (t->step[i].time == ST_NOTE && t->step[i].n) { lo += t->step[i].note[0]; cnt++; chord += t->step[i].n > 1u; }
    r = drum_track(t) ? RL_DRUM : gs.g && gs.role[k] != RL_DRUM ? gs.role[k] : cnt && lo / cnt < 48u ? RL_BASS :
        chord * 3u > cnt && cnt ? RL_PAD : rng() % 2u ? RL_LEAD : RL_ARP;
    gp.seed = (uint16_t)(rng() % 10000u);
    if (!gs.g || gs.root != t->p[P_ROOT] || gs.scale != t->p[P_SCALE]) {   /* (no piece here: its choices made up) */
        uint32_t m = SCALE_MASK[(uint32_t)t->p[P_SCALE] % (sizeof SCALE_MASK / sizeof SCALE_MASK[0])], c, d;
        gs.gi = gs.g && gs.gi < NGENRE ? gs.gi : rng() % NGENRE;
        gmut = GENRE[gs.gi]; gs.g = &gmut; gs.mutant = 0; gx.on = 0;
        gseed(GS_PICK);
        gen_pick();
        for (d = 0, c = 0; c < 12u; c++) d += (m >> c) & 1u;
        gs.root = t->p[P_ROOT];
        if (d == 7u && t->p[P_SCALE] != 10) {           /* (its own mode, LOC aside) */
            gs.scale = t->p[P_SCALE];
            for (d = 0, c = 0; c < 12u && d < 7u; c++) if ((m >> c) & 1u) gs.sc[d++] = (uint8_t)c;
            gplan(0);
        }
        gs.kick = 0;
        for (c = 0; c < NTRK; c++)                      /* (the kick a bass answers: the DRUM track's) */
            if (drum_track(&trk[c]) && &trk[c] != t)
                for (i = 0; i < dlen(&trk[c]); i++) gs.kick |= (uint64_t)(trk[c].step[i].time == ST_NOTE && (trk[c].step[i].hit & 1u)) << i;
    }
    gs.ba = gs.g->bass[rng() % 3u];
    if (gmut.lead == LD_NONE) gmut.lead = LD_HOOK;      /* (asked for: a lead) */
    for (i = 0; i < GP_N; i++) if (!gs.amt[i]) gs.amt[i] = 60;
    gs.role[k] = (uint8_t)r; gs.act[r] = 1; gs.trk_of[r] = (uint8_t)k;
    len = (uint32_t)t->p[P_SLEN];
    if (len < 8u || len > NSTEP) len = gs.len < 16u ? 16u : gs.len;
    load_begin(t, LOAD_PAT);
    latch_drop_req |= (uint8_t)(1u << k);
    for (cnt = 0; cnt < 4u; cnt++) {                    /* (never the press before's again: another stream, three times
                                                         * at most) */
        for (i = 0; i < NSTEP; i++) step_clear(&t->step[i]);
        gen_role(t, k, len);
        if (steps_sig(t) != dsq_last[k]) break;
        gp.seed = (uint16_t)(rng() % 10000u);
        gs.ba = gs.g->bass[rng() % 3u];
    }
    dsq_last[k] = steps_sig(t);
    t->p[P_SLEN] = (int16_t)len;
    if (r != RL_DRUM) dlevel(t, len);
    load_end(t);
    gp.seed = s0;
    return RN[r];
}
/* (FACTORY) the GEN screen (HOME's GEN 1..3) and what only it used are removed: what is left is the generator's core
 * that SEQ + SELECT dices a track's sequence with (dice_seq) */

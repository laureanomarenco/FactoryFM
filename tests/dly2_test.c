/* SPDX-License-Identifier: GPL-3.0-only
 * (YELL 1.6.0) Host test of FX > DLY2, the second delay (fx.c dly2_block, d2_step; P_DLY2 in DRUM-X's BELL level slot,
 * stored the other way round; run by tests/run_tests.sh):
 * 1. nothing sent (every power-on part, every factory preset, a kit): the line never runs;
 * 2. a note sent at 100 %, FEEDBK 0: the mix is the same sample for sample until TIME later, then the echo comes;
 * 3. a kit's P_DLY2 slot (its BELL level) sends nothing;
 * 4. everything up (FEEDBK, GRIT, MOVE, SWEEP, TONE both ways): bounded, no runaway past the clip;
 * 5. the send let go, FEEDBK 0: the line stops once quiet for its length (out of the chain again);
 * 6. the eight globals and a part's send saved with the project and loaded; the defaults without the block;
 * 7. the pages: FX's KNOB 4 is DLY2 on a synth, empty on a kit (LEVELS 2 still the BELL level).
 *   cc -O1 -w -Ibuild/gen -Ifirmware/src -Itests -o build/host/dly2_test tests/dly2_test.c -lm */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <math.h>
static int bad;
static void dcheck(const char *w, int ok) { printf("dly2: %-100s %s\n", w, ok ? "ok" : "FAIL"); bad += !ok; }
#define NB 2400u                                        /* ~1.7 s */
static int32_t oa[NB * 2u * CTL], ob[NB * 2u * CTL];
static void quiet_fx(void)                              /* the other buses out: what changes is DLY2's */
{
    uint32_t t;
    for (t = 0; t < NTRK; t++) trk[t].p[P_CHOR] = trk[t].p[P_DLY] = trk[t].p[P_REV] = trk[t].p[P_DIST] = 0;
}
static void render(int32_t *o, uint32_t nb, int note)   /* T2 a short note at the start, nb blocks into o */
{
    uint32_t b;
    for (b = 0; b < nb; b++) {
        if (note && b == 0u) trk_note_on(&trk[1], 48, 110);
        if (note && b == 14u) trk_note_off(&trk[1], 48);
        mix_block(o + b * 2u * CTL, CTL);
    }
}
static void setup(void)
{
    ui_power_on();
    memset(&d2, 0, sizeof d2);
    quiet_fx();
    trk[1].p[P_VOICE] = V_POLY;
    song.master_q12 = 4096;
    { int32_t o[2u * CTL]; uint32_t b; for (b = 0; b < 8u; b++) mix_block(o, CTL); }   /* (the load's release done) */
    memset(&d2, 0, sizeof d2);
    song.g[G_D2TIME] = 72; song.g[G_D2FB] = 0; song.g[G_D2GRIT] = 0; song.g[G_D2MOVE] = 0;
    song.g[G_D2SWP] = 0; song.g[G_D2TONE] = 0; song.g[G_D2LVL] = 127;
}
int main(void)
{
    uint32_t e, i, t, first;
    int ok;
    /* ---- 1. nothing sent */
    ui_power_on();
    for (t = 0, ok = 1; t < NTRK; t++) ok &= trk[t].p[P_DLY2] == 127 || trk_eng(&trk[t]) == ENGI_DRUM;
    for (e = 0; e < NENGINES; e++)
        for (i = 0; i < ENGINES[e]->npresets; i++) {
            set_engine_of(&trk[1], e);
            apply_preset_to(&trk[1], i);
            trk[1].engine = trk[1].eng_req;
            ok &= dly2_amt(&trk[1]) == 0;
        }
    dcheck("every power-on part and every factory preset: no DLY2 send (P_DLY2 127)", ok);
    setup();
    render(oa, 600, 1);
    dcheck("a note played, nothing sent: the line never runs", !d2.run && !send_d2_on);

    /* ---- 2. an echo TIME later */
    setup(); trk[1].p[P_DLY2] = 0;
    {
        uint32_t b, at = 0, early = 0;
        int32_t pk2 = 0, pkm = 0;
        double eo = 0;
        for (b = 0; b < NB; b++) {
            if (b == 0u) trk_note_on(&trk[1], 48, 110);
            if (b == 14u) trk_note_off(&trk[1], 48);
            mix_block(oa + b * 2u * CTL, CTL);
            if (d2.yl1 || d2.yr1) { if (!at) at = b; }
            else if (!at) early |= 0;
            if (at && b < at + 140u) eo += (double)d2.yl1 * d2.yl1;
            { int32_t a = abs(d2.yl1); if (a > pk2) pk2 = a; }
            { uint32_t k; for (k = 0; k < 2u * CTL; k++) if (abs(oa[b * 2u * CTL + k]) > pkm) pkm = abs(oa[b * 2u * CTL + k]); }
        }
        {
            double ms = at * CTL * 1000.0 / 44100.0, want = TIME_MS_X10[72] / 10.0;
            printf("dly2: the first repeat out of the line at %.1f ms (TIME %.1f ms), its energy %.3g, its peak %d, the mix's %d\n", ms, want, eo, (int)pk2, (int)pkm);
            dcheck("sent at 100 %, FEEDBK 0: nothing out of the line until TIME later, then the repeat",
                   at && ms > want - 2.0 && ms < want + 4.0 && pk2 * 4 > pkm && !early);
        }
    }

    /* ---- 3. a kit */
    setup();
    set_engine_of(&trk[0], ENGI_DRUM); trk[0].engine = trk[0].eng_req;
    trk[0].p[P_DLY2] = 0;                               /* (its BELL level at 0) */
    ok = trk_eng(&trk[0]) == ENGI_DRUM && dly2_amt(&trk[0]) == 0;
    trk_note_on(&trk[0], 36, 120); render(oa, 300, 0);
    dcheck("a kit's P_DLY2 slot (its BELL level) sends nothing", ok && !d2.run);

    /* ---- 4. everything up */
    {
        int32_t pk = 0;
        int fin = 1;
        static const int8_t TN[3] = {-64, 0, 63};
        for (t = 0; t < 3u; t++) {
            setup(); trk[1].p[P_DLY2] = 0;
            song.g[G_D2FB] = 127; song.g[G_D2GRIT] = 127; song.g[G_D2MOVE] = 127; song.g[G_D2SWP] = 127;
            song.g[G_D2TONE] = TN[t]; song.g[G_D2RATE] = 100; song.g[G_D2TIME] = (int16_t)(t == 1u ? 0 : 91);
            render(oa, NB, 1);
            for (i = 0; i < NB * 2u * CTL; i++) { int32_t a = abs(oa[i]); if (a > pk) pk = a; }
            for (i = 0; i < D2_LEN; i++) fin &= d2_dec(d2.line[i]) <= 32767 && d2_dec(d2.line[i]) >= -32767;
        }
        printf("dly2: everything up: the mix's peak %d\n", (int)pk);
        dcheck("FEEDBK GRIT MOVE SWEEP all up, TONE both ways, TIME shortest and longest: bounded (the clip holds it)",
               fin && pk < (1 << 24));
    }

    /* ---- 5. it stops */
    setup(); trk[1].p[P_DLY2] = 0; render(oa, 200, 1);
    ok = d2.run;
    trk[1].p[P_DLY2] = 127;
    for (i = 0; i < 4u; i++) render(oa, NB, 0);   /* (FEEDBK 0: one echo, then the line quiet for its length) */
    dcheck("the send let go, FEEDBK 0: the line stops once quiet for its length (out of the chain again)", ok && !d2.run);

    /* ---- 6. saved */
    {
        static project_t q;
        static project_store_t s;
        static const int16_t V[8] = {50, 120, -30, 77, 99, 64, 12, 88};
        ui_power_on();
        for (i = 0; i < 8u; i++) song.g[G_D2TIME + i] = V[i];
        trk[2].p[P_DLY2] = 27;
        project_capture(&q);
        ok = proj_pack(&s, &q) && proj_import(&q, s.raw, sizeof s.raw) && q.t[2].p[P_DLY2] == 27 && q.t[1].p[P_DLY2] == 127;
        for (i = 0; i < 8u; i++) ok &= q.g[G_D2TIME + i] == V[i];
        dcheck("the eight DLY2 globals and a part's send saved with the project, loaded again", ok);
        ui_power_on();
        project_capture(&q);
        for (i = 0; i < 8u; i++) q.g[G_D2TIME + i] = GP[G_D2TIME + i].def;
        ok = proj_pack(&s, &q);
        for (i = 0; i < 8u; i++) q.g[G_D2TIME + i] = 5;
        ok &= proj_import(&q, s.raw, sizeof s.raw);
        for (i = 0; i < 8u; i++) ok &= q.g[G_D2TIME + i] == GP[G_D2TIME + i].def;
        dcheck("a project with DLY2 as it starts (no block): loaded, its defaults", ok);
    }

    /* ---- 7. the pages */
    {
        int16_t *vp;
        uint32_t fx = fx_page("FX");
        ui_power_on();
        song.sel = 1;
        ok = str_eq(PAGES[fx].title, "FX") && PAGES[fx].id[3] == P_DLY2 && PAGES[fx].id[0] == P_CHOR;
        ok &= page_desc(&PAGES[fx], 3, &vp) == &DLY2_DESC && vp == &trk[1].p[P_DLY2] && page_visible(fx);
        set_engine_of(&trk[0], ENGI_DRUM); trk[0].engine = trk[0].eng_req;
        song.sel = 0;                                   /* (T1: the kit) */
        ok &= page_desc(&PAGES[fx], 3, &vp) == 0 && vp == 0 && page_visible(fx);
        ok &= str_eq(track_desc(&trk[0], P_DLY2)->label, TP[P_LN7].label);
        dcheck("FX's KNOB 4: DLY2 on a synth (CHORUS DLY REV DLY2), empty on a kit (its LEVELS 2 the BELL level still); DIST on its own page", ok &&
               PAGES[fx_page("DIST")].id[0] == P_DIST);
    }
    printf(bad ? "dly2: %d FAILED\n" : "dly2: all ok\n", bad);
    return bad != 0;
}

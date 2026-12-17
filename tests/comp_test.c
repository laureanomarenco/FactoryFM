/* SPDX-License-Identifier: GPL-3.0-only
 * (YELL) Host test of FX > COMP, a part's compressor (fx.c track_comp; run by tests/run_tests.sh):
 * 1. off (COMP 0 %, stored 127): the part untouched, bit for bit; every factory preset, a project of 1.0.0 and a new
 *    project start with it off;
 * 2. on: a loud steady tone loses what the curve says (the ratio between two levels above the threshold), a quiet one
 *    under the threshold only gets the make-up; never past full scale x4, no runaway; SPEED fast settles in a few ms,
 *    slow takes tens; turned off again: back to bit for bit once the gain is at 1;
 * 3. saved with the project and loaded again.
 *   cc -O1 -w -Ibuild/gen -Ifirmware/src -Itests -o build/host/comp_test tests/comp_test.c -lm */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"
#include <math.h>
static int bad;
static void ccheck(const char *w, int ok) { printf("comp: %-96s %s\n", w, ok ? "ok" : "FAIL"); bad += !ok; }
#define NB 1200u
static int32_t in[NB * CTL], o[NB * CTL];
static void tone(int32_t amp)                           /* a 220 Hz sine */
{
    uint32_t i;
    for (i = 0; i < NB * CTL; i++) in[i] = (int32_t)(amp * sin(2 * 3.14159265358979 * 220.0 * i / 44100.0));
}
static void run(uint32_t from, uint32_t nb)             /* blocks from .. from + nb of in through track_comp, into o */
{
    uint32_t b;
    for (b = from; b < from + nb; b++) {
        memcpy(o + b * CTL, in + b * CTL, CTL * sizeof o[0]);
        track_comp(&trk[0], o + b * CTL, CTL);
    }
}
static double peak_db(uint32_t b0, uint32_t b1)         /* o's peak over blocks b0 .. b1, dB against full scale */
{
    int32_t m = 1;
    uint32_t i;
    for (i = b0 * CTL; i < b1 * CTL; i++) if (abs(o[i]) > m) m = abs(o[i]);
    return 20.0 * log10(m / 32768.0);
}
static void reset_comp(void) { memset(comp_env, 0, sizeof comp_env); memset(comp_g, 0, sizeof comp_g); }
int main(void)
{
    uint32_t e, i, t;
    int ok;
    ui_power_on();
    set_engine_of(&trk[0], ENGI_ANALOG); apply_preset_to(&trk[0], 0);
    /* ---- 1. off */
    tone(20000); reset_comp(); trk[0].p[P_COMP] = 127; run(0, NB);
    ccheck("COMP 0 % (stored 127): the part untouched, bit for bit", !memcmp(in, o, sizeof in));
    for (e = 0, ok = 1; e < NENGINES; e++)
        for (i = 0; i < ENGINES[e]->npresets; i++) {
            set_engine_of(&trk[1], e);
            apply_preset_to(&trk[1], i);
            ok &= e == ENGI_ANALOG && i >= ANALOG_GTR ? trk[1].p[P_COMP] == 127 - PRESET_XFX[i - ANALOG_GTR].comp :
                  trk[1].p[P_COMP] == 127;
        }
    ccheck("every factory preset starts with COMP off (YELL 1.5.1: but the guitars, engines.c PRESET_XFX)", ok);
    ui_power_on();
    for (t = 0, ok = 1; t < NTRK; t++) ok &= trk[t].p[P_COMP] == 127;
    ccheck("the power-on project: COMP off on every track", ok);
    {
        static uint8_t f[PROJ_STORE_SIZE];
        static project_t q;
        FILE *fp = fopen("tests/ref/flt_v100.fun", "rb");
        ok = fp && fread(f, 1, sizeof f, fp) == sizeof f && proj_import(&q, f, sizeof f);
        if (fp) fclose(fp);
        for (t = 0; ok && t < NTRK; t++) ok &= q.t[t].p[P_COMP] == 127;
        ccheck("a project of FACTORY 1.0.0 loads with COMP off", ok);
    }
    ui_power_on();
    /* ---- 2. on */
    {
        double loud, louder, quiet, g;
        int32_t a = 100, th = COMP_FS - 64 - a * 1152 / 127, sl = 128 + a * 85 / 127, mk;
        double ratio = 256.0 / (256 - sl), exp_slope = 1.0 / ratio;
        (void)comp_curve(0, a, &mk);
        trk[0].p[P_COMP] = (int16_t)(127 - a); trk[0].p[P_CSPD] = 64;
        tone(8000); reset_comp(); run(0, NB); loud = peak_db(NB - 200, NB);
        tone(16000); reset_comp(); run(0, NB); louder = peak_db(NB - 200, NB);
        g = (louder - loud) / 6.0206;
        printf("comp: COMP %d: threshold %.1f dB, ratio %.2f:1, make-up %.1f dB; 8000 -> %.2f dB, 16000 -> %.2f dB: slope %.3f (%.3f)\n",
               a * 100 / 127, (th - COMP_FS) * 6.0206 / 256, ratio, mk * 6.0206 / 256, loud, louder, g, exp_slope);
        ccheck("on: 6 dB more in, above the threshold: 6 dB / ratio more out (within 0.08)", fabs(g - exp_slope) < 0.08);
        tone(400); reset_comp(); run(0, NB); quiet = peak_db(NB - 200, NB);
        ccheck("  a quiet tone under the threshold: only the make-up (its gain within 0.5 dB)",
              fabs(quiet - 20 * log10(400.0 / 32768) - mk * 6.0206 / 256) < 0.5);
        tone(200000); reset_comp(); run(0, NB);
        for (i = 0, ok = 1; i < NB * CTL; i++) ok &= abs(o[i]) <= 4 * 200000;
        ccheck("  very loud: bounded, the gain under x1", ok && peak_db(NB - 200, NB) < 20 * log10(200000.0 / 32768));
    }
    {   /* SPEED: from silence to a loud tone, how long the gain takes to come within 1 dB of where it settles */
        uint32_t fast, slow, k;
        for (k = 0; k < 2u; k++) {
            uint32_t b, at = NB;
            double end;
            trk[0].p[P_COMP] = 0; trk[0].p[P_CSPD] = k ? 127 : 0;
            tone(24000); reset_comp(); run(0, NB);
            end = comp_g[0];
            for (b = 0; b < NB; b++) {
                int32_t g;
                memcpy(o, in + b * CTL, CTL * sizeof o[0]);
                if (!b) reset_comp();
                track_comp(&trk[0], o, CTL);
                g = comp_g[0];
                if (fabs(20 * log10((double)g / end)) < 1.0) { at = b; break; }
            }
            if (k) fast = at; else slow = at;
        }
        printf("comp: within 1 dB after %.1f ms (SPEED 100 %%), %.1f ms (0 %%)\n", fast * CTL * 1000.0 / 44100, slow * CTL * 1000.0 / 44100);
        ccheck("SPEED: fast settles within 5 ms, slow takes 15 ms or more", fast * CTL * 1000u < 5u * 44100u && slow * CTL * 1000u >= 15u * 44100u);
    }
    {   /* turned off: back to bit for bit once the gain is at 1 */
        trk[0].p[P_COMP] = 0; tone(20000); reset_comp(); run(0, 300);
        trk[0].p[P_COMP] = 127; run(300, 300);
        ok = comp_g[0] == 0 && !memcmp(in + 400 * CTL, o + 400 * CTL, 200 * CTL * sizeof o[0]);
        ccheck("turned off: out of the chain again (bit for bit) a few blocks after", ok);
    }
    {   /* 3. saved and loaded */
        static project_t q;
        static project_store_t s;
        ui_power_on();
        trk[2].p[P_COMP] = 40; trk[2].p[P_CSPD] = 90;
        project_capture(&q);
        ok = proj_pack(&s, &q) && proj_import(&q, s.raw, sizeof s.raw) && q.t[2].p[P_COMP] == 40 && q.t[2].p[P_CSPD] == 90 &&
             q.t[1].p[P_COMP] == 127;
        ccheck("COMP and SPEED saved with the project, loaded again", ok);
    }
    {   /* the page's names */
        const param_desc_t *d = track_desc(&trk[0], P_COMP), *sp = track_desc(&trk[0], P_CSPD);
        ccheck("the page's cards: COMP (127 = 0 %) and SPEED", str_eq(d->label, "COMP") && d->fmt == F_PCTINV && d->def == 127 &&
              str_eq(sp->label, "SPEED"));
    }
    printf(bad ? "comp: %d FAILED\n" : "comp: all ok\n", bad);
    return bad != 0;
}

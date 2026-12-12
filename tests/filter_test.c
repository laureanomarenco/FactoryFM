/* SPDX-License-Identifier: GPL-3.0-only
 * (FACTORY) Host test of EDIT > HP+LP and FILTER (voice.c track_filter; run by tests/run_tests.sh):
 * 1. the responses, white noise through track_filter: the HP and the LP at once, the BP after both, everything off the
 *    input untouched; no step when one comes in or goes out; nothing past the range at the extremes.
 * 2. a project FACTORY 1.0.0 wrote (tests/ref/flt_v100.fun: 123 parameters, one filter of a TYPE): LP as it was, HP and
 *    BP / COMB at their own CUT RES, the automation of the old CUT and the ids of E0..E7 with them; written again, the same.
 * 3. the generator's recipes' TYPE, and the editor's TYPE 1 (the old HP). */
#define main hostsim_main
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
#include "../firmware/src/project.c"
static int bad;
static void check(const char *w, int ok) { printf("filter: %-96s %s\n", w, ok ? "ok" : "FAIL"); bad += !ok; }
#define NB 1500u
static int32_t in[NB * CTL], o[NB * CTL];
static void set(int32_t hc, int32_t hr, int32_t lc, int32_t lr, int32_t ty, int32_t bc, int32_t br)
{
    int16_t *p = trk[0].p;
    p[P_HCUT] = hc; p[P_HRES] = hr; p[P_FCUT] = lc; p[P_FRES] = lr; p[P_FTYPE] = ty; p[P_BCUT] = bc; p[P_BRES] = br;
}
static void run(void)
{
    uint32_t b;
    memset(tf_on, 0, sizeof tf_on);
    memcpy(o, in, sizeof o);
    for (b = 0; b < NB; b++)
        track_post(&trk[0], ENGINES[trk[0].engine], o + b * CTL, CTL);
}
static double gain(double hz)                           /* dB, o against in, about hz */
{
    double a = 0, b = 0;
    int k, i, N = 4096, m;
    for (k = -8; k <= 8; k++)
        for (m = 0; m < 8; m++) {
            double w = 2 * 3.14159265358979 * hz * (1 + k * 0.01) / 44100.0, c = 2 * cos(w), x1 = 0, x2 = 0, y1 = 0, y2 = 0;
            const int32_t *pi = in + 8192 + m * N, *po = o + 8192 + m * N;
            if (8192 + (m + 1) * N > (int)(NB * CTL)) break;
            for (i = 0; i < N; i++) {
                double h = 0.5 - 0.5 * cos(2 * 3.14159265358979 * i / N), x = pi[i] * h + c * x1 - x2, y = po[i] * h + c * y1 - y2;
                x2 = x1; x1 = x; y2 = y1; y1 = y;
            }
            a += x1 * x1 + x2 * x2 - c * x1 * x2;
            b += y1 * y1 + y2 * y2 - c * y1 * y2;
        }
    return 10 * log10((b + 1e-9) / (a + 1e-9));
}
static int32_t jump(uint32_t from, uint32_t to)         /* the largest step between two samples */
{
    int32_t m = 0, d;
    uint32_t i;
    for (i = from * CTL + 1u; i < to * CTL; i++) { d = o[i] - o[i - 1]; if (d < 0) d = -d; if (d > m) m = d; }
    return m;
}
int main(void)
{
    uint32_t i, b, t;
    uint32_t r = 1;
    double lo, mid, hi;
    char m[160];
    host_tracks_init();
    host_preset(&trk[0], 2, 0);                         /* PHASE: no filter of its own */
    trk[0].engine = trk[0].eng_req;
    trk[0].p[P_LD_FLT] = trk[0].p[P_ED_FLT] = 0;
    for (i = 0; i < NB * CTL; i++) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; in[i] = (int32_t)(r >> 19) - 4096; }
    set(0, 0, 127, 0, 0, 64, 30); run();
    check("HP 0, LP open, FILTER OFF: the input untouched", !memcmp(in, o, sizeof in));
    set(48, 0, 88, 0, 0, 64, 30); run();                /* HP ~350 Hz, LP ~3 kHz */
    lo = gain(CUTOFF_HZ[48] / 5.0); mid = gain(sqrt((double)CUTOFF_HZ[48] * CUTOFF_HZ[88])); hi = gain(CUTOFF_HZ[88] * 4.0);
    snprintf(m, sizeof m, "HP %u Hz and LP %u Hz at once: %.1f dB below, %.1f between, %.1f above", CUTOFF_HZ[48], CUTOFF_HZ[88], lo, mid, hi);
    check(m, lo < -18 && mid > -4 && mid < 2 && hi < -14);
    set(48, 110, 88, 110, 0, 64, 30); run();
    check("their RES: a peak at each cut", gain(CUTOFF_HZ[48]) > 6 && gain(CUTOFF_HZ[88]) > 6);
    set(48, 0, 88, 0, 2, 68, 60); run();
    check("BP after them: its band kept, what HP and LP cut stays cut further", gain(CUTOFF_HZ[68]) > -6 && gain(CUTOFF_HZ[48] / 5.0) < lo - 6 && gain(CUTOFF_HZ[88] * 4.0) < hi - 6);
    {   /* in and out, on a steady low sine */
        int32_t s0, worst = 0;
        static int32_t keep[NB * CTL];
        memcpy(keep, in, sizeof in);
        for (i = 0; i < NB * CTL; i++) in[i] = (int32_t)(9000 * sin(2 * 3.14159265358979 * 110 * i / 44100.0));
        memcpy(o, in, sizeof o); s0 = jump(0, NB);
        for (t = 0; t < 4u; t++) {
            if (t == 1u) continue;                      /* (the LP: over a block, as JIANT's) */
            memcpy(o, in, sizeof o); memset(tf_on, 0, sizeof tf_on);
            for (b = 0; b < NB; b++) {
                int on = (b / 300u) & 1u;
                set(t == 0 && on ? 60 : 0, 0, t == 1 && on ? 40 : 127, 0, t >= 2 && on ? (int32_t)t : 0, 40, 20);
                track_post(&trk[0], ENGINES[trk[0].engine], o + b * CTL, CTL);
            }
            if (jump(1, NB) > worst) worst = jump(1, NB);
        }
        snprintf(m, sizeof m, "HP, BP, COMB turned on and off under a sine: the largest step %d, the sine's own %d", worst, s0);
        check(m, worst < 3 * s0);
        memcpy(in, keep, sizeof in);
    }
    {   /* the extremes, hot */
        int ok = 1;
        static const int16_t V[4] = {1, 40, 90, 127};
        for (i = 0; i < NB * CTL; i++) in[i] *= 12;
        for (t = 0; t < 3u * 64u; t++) {
            set(V[t & 3u], 127, V[(t >> 2) & 3u], 127, t / 64u ? (int32_t)(t / 64u) + 1 : 0, V[(t >> 4) & 3u], 127);
            memset(tf_on, 0, sizeof tf_on);
            memcpy(o, in, 200u * CTL * sizeof o[0]);
            for (b = 0; b < 200u; b++) track_post(&trk[0], ENGINES[trk[0].engine], o + b * CTL, CTL);
            for (i = 0; i < 200u * CTL; i++) ok &= o[i] > -60000 && o[i] < 60000;
        }
        check("every filter at full RES, loud, cuts at the ends: bounded", ok);
    }
    {   /* a project of 1.0.0 */
        static uint8_t f[PROJ_STORE_SIZE];
        static project_t q, q2;
        static project_store_t s;
        static const uint8_t TO[6] = {P_E4, P_HCUT, P_BCUT, P_HCUT, P_BCUT, P_BCUT};
        static const int16_t TY[6] = {0, 0, 2, 0, 3, 2};
        FILE *fp = fopen("tests/ref/flt_v100.fun", "rb");
        int ok = fp && fread(f, 1, sizeof f, fp) == sizeof f && f[66] == 123u;
        if (fp) fclose(fp);
        check("a project of FACTORY 1.0.0 (123 parameters) loads", ok && proj_import(&q, f, sizeof f));
        for (t = 0, ok = 1; t < 6u; t++) {
            const int16_t *p = q.t[t].p;
            uint32_t c = q.t[t].engine == ENGI_ANALOG ? P_E4 : P_FCUT;
            ok &= p[P_FTYPE] == TY[t] && p[TO[t]] == (int16_t)(40 + t) && p[TO[t] + 1u] == (int16_t)(50 + t) && p[P_E0] == 2;
            if (t) ok &= p[c] == 127 && p[c + 1u] == 0;
            if (TO[t] != P_HCUT) ok &= p[P_HCUT] == 0;
        }
        check(".. LP as it was; HP, BP, COMB: their own CUT RES, the LP open; E0..E7 in their places", ok);
        for (t = 0, ok = q.motion.count == 12; t < 6u; t++)
            ok &= MOTION_ID(&q.motion.event[t * 2u]) == TO[t] && MOTION_ID(&q.motion.event[t * 2u + 1u]) == P_E1 &&
                  (q.motion.event[t * 2u + 1u].param & MOTION_LOCK) && MOTION_VAL(&q.motion.event[t * 2u]) == (int32_t)(33 + t);
        check(".. its CUT automation follows the filter, a lock on E1 stays E1's", ok);
        ok = proj_pack(&s, &q) && s.raw[66] == P_COUNT && proj_import(&q2, s.raw, sizeof s.raw);
        for (t = 0; ok && t < 6u; t++) ok &= !memcmp(q.t[t].p, q2.t[t].p, sizeof q.t[t].p);
        check(".. saved and loaded again: the same", ok && !memcmp(&q.motion, &q2.motion, sizeof q.motion));
    }
    check("TYPE 1 (the old HP) from the editor: OFF; COMB stays", param_fit(&TP[P_FTYPE], 1) == 0 && param_fit(&TP[P_FTYPE], 3) == 3);
    return bad != 0;
}

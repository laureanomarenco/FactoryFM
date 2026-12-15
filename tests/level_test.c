/* SPDX-License-Identifier: GPL-3.0-only
 * (FACTORY) Host test of the factory presets' starting LEVEL (engines.c PRESET_LVL, preset_level; run by
 * tests/run_tests.sh): every preset of every engine played alone at its starting LEVEL, its part's stem (dry + FX
 * return, before the master: no leveler, limiter or MASTER knob) measured as loudness (ITU-R BS.1770: K-weighted,
 * 400 ms blocks, gated; LUFS of the part). Each must land within LT_TOL dB of its role's target (bass and pad -29, lead
 * -34, a kit -23.6, the rest -32), unless the table holds it at the cap (112: it would need more) or at 104 on
 * purpose (ANIMAL's DOVE, which this phrase does not play right). The phrase by the preset's type: bass 8ths low, a pad
 * four-note chords, a kit kick snare and hats, the rest 8ths of a melody.
 *   build/host/level_test        prints every preset (name, loudness at 104, at its LEVEL, the target) and the checks
 *   LT_SUGGEST=1 ...             also the LEVEL each one would need (a new preset: its value for engines.c) */
#define main hostsim_main
#include "hostsim.c"
#undef main
#define LT_TOL 3.0
#define LT_SECS 8
#define LT_CAP 112
typedef struct { double b0, b1, b2, a1, a2, z1, z2; } lt_bq_t;
static double lt_bq(lt_bq_t *f, double x)
{
    double y = f->b0 * x + f->z1;
    f->z1 = f->b1 * x - f->a1 * y + f->z2;
    f->z2 = f->b2 * x - f->a2 * y;
    return y;
}
static float lt_buf[LT_SECS * FS + CTL];
static uint32_t lt_n;
static void lt_run(uint32_t ms)
{
    uint32_t end = lt_n + ms * FS / 1000u, i;
    while (lt_n < end) {
        int32_t o[2 * CTL];
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, lt_n++)
            if (lt_n < LT_SECS * FS)
                lt_buf[lt_n] = (float)(stem_buf[0][i] + ((stem_fx[0][i] + stem_fx[1][i]) >> 1));
    }
}
static double lt_lufs(void)
{   /* BS.1770 at 44.1 kHz: the shelf, the high-pass; 400 ms blocks every 100 ms; gates -70 LUFS, then -10 LU */
    lt_bq_t s = {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585, 0, 0};
    lt_bq_t h = {1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621, 0, 0};
    static double z[LT_SECS * FS], bl[200];
    uint32_t n = lt_n < LT_SECS * FS ? lt_n : LT_SECS * FS, w = FS * 4u / 10u, i, a;
    int k = 0, j, c = 0;
    double sum = 0, gate;
    for (i = 0; i < n; i++)
        z[i] = lt_bq(&h, lt_bq(&s, lt_buf[i] / 32768.0));
    for (a = 0; a + w <= n && k < 200; a += w / 4u) {
        double e = 0;
        for (i = a; i < a + w; i++) e += z[i] * z[i];
        bl[k++] = e / w;
    }
    for (j = 0; j < k; j++) if (-0.691 + 10 * log10(bl[j] + 1e-20) > -70) { sum += bl[j]; c++; }
    if (!c) return -99;
    gate = -0.691 + 10 * log10(sum / c) - 10;
    for (j = 0, sum = 0, c = 0; j < k; j++) if (-0.691 + 10 * log10(bl[j] + 1e-20) > gate) { sum += bl[j]; c++; }
    return c ? -0.691 + 10 * log10(sum / c) : -99;
}
static void lt_play(track_t *t, uint32_t tag, int drum)
{
    static const uint8_t BASS[8] = {36, 36, 43, 36, 39, 36, 41, 43}, MEL[8] = {60, 63, 67, 70, 72, 67, 63, 65};
    static const uint8_t CH[2][4] = {{48, 55, 60, 63}, {46, 53, 58, 62}};
    int bar, s, i;
    for (bar = 0; bar < 4; bar++) {
        if (drum)
            for (s = 0; s < 8; s++) {
                if (s % 4 == 0) input_on(t, 36, 110);
                if (s % 4 == 2) input_on(t, 38, 110);
                input_on(t, 42, 90);
                lt_run(20);
                input_off(t, 36); input_off(t, 38); input_off(t, 42);
                lt_run(230);
            }
        else if (tag == PT_PAD) {
            for (i = 0; i < 4; i++) input_on(t, CH[bar & 1][i], 100);
            lt_run(1800);
            for (i = 0; i < 4; i++) input_off(t, CH[bar & 1][i]);
            lt_run(200);
        } else
            for (s = 0; s < 8; s++) {
                uint32_t n = tag == PT_BASS ? BASS[s] : MEL[s];
                input_on(t, n, 100); lt_run(150);
                input_off(t, n); lt_run(100);
            }
    }
}
static double lt_target(uint32_t tag)
{
    return tag == PT_DRUM ? -23.6 : tag == PT_BASS || tag == PT_PAD ? -29.0 : tag == PT_LEAD ? -34.0 : -32.0;
}
static double lt_db(uint32_t lv) { return 20.0 * log10((double)LEVEL_Q12[lv & 127u] / LEVEL_Q12[104]); }
/* one preset alone, at LEVEL lv; in a child (a clean state each time, as tests/regress.c) */
static double lt_measure(uint32_t e, uint32_t pi, uint32_t lv)
{
    int fd[2];
    double l = -99;
    if (pipe(fd)) return l;
    if (!fork()) {
        uint32_t i;
        close(fd[0]);
        host_tracks_init();
        fx_stems = 1;
        host_preset(&trk[0], e, pi);
        trk[0].p[P_LEVEL] = (int16_t)lv;
        for (i = 1; i < NPART; i++) trk[i].p[P_LEVEL] = 0;
        lt_run(50);
        lt_n = 0;
        lt_play(&trk[0], PR_TAG(&ENGINES[e]->presets[pi]), e == ENGI_DRUM);
        l = lt_lufs();
        if (write(fd[1], &l, sizeof l) != sizeof l) _exit(1);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &l, sizeof l) != sizeof l) l = -99;
    close(fd[0]);
    wait(NULL);
    return l;
}
int main(void)
{
    uint32_t e, pi, n = 0, bad = 0, held = 0, k;
    int sug = getenv("LT_SUGGEST") != NULL;
    for (e = 0; e < NENGINES; e++) {
        const engine_t *en = ENGINES[e];
        int tabled = 0;
        for (k = 0; k < sizeof PRESET_LVL / sizeof PRESET_LVL[0]; k++) tabled |= PRESET_LVL[k].e == en;
        if (eng_gone(e) || !tabled) continue;
        for (pi = 0; pi < en->npresets; pi++) {
            uint32_t lv = preset_level(e, pi), tag = PR_TAG(&en->presets[pi]);
            double l = lt_measure(e, pi, lv), t = lt_target(tag), d = l - t;
            int capped = lv == LT_CAP && d < 0, kept = lv == PRESET_LVL_DEF && e == ENGI_ANIMAL && !strcmp(en->presets[pi].name, "DOVE");
            int ok = fabs(d) <= LT_TOL || capped || kept;
            printf("level: %-7s %2u %-12s LEVEL %3u: %6.1f LUFS, target %5.1f (%+5.1f)%s", en->name, pi, en->presets[pi].name, lv, l, t, d,
                   capped ? " held at the cap" : kept ? " kept at 104" : "");
            if (sug) printf("  [needs LEVEL %d]", (int)lround(lv + 2.0 * (t - l)));
            printf(" %s\n", ok ? "ok" : "FAIL");
            n++; bad += !ok; held += capped || kept;
        }
    }
    printf("level: %u presets, %u within %.0f dB of their role's target (%u held), %u off %s\n", n, n - bad, LT_TOL, held, bad, bad ? "FAIL" : "ok");
    {   /* the curve the table assumes: LEVEL about 0.5 dB a step around 104 */
        int ok = fabs(lt_db(58) + 23.0) < 1.5 && fabs(lt_db(112) - 4.0) < 1.0;
        printf("level: LEVEL 58 is %.1f dB, 112 %+.1f dB against 104 (about 0.5 dB a step) %s\n", lt_db(58), lt_db(112), ok ? "ok" : "FAIL");
        bad += !ok;
    }
    return bad != 0;
}

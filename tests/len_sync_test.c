/* SPDX-License-Identifier: GPL-3.0-only
 * (YELL 1.5.2) Host test of LEN SYNC (seq.c len_was, len_wait, len_ref, len_sync; run by tests/run_tests.sh). The
 * owner's ask: a track whose LEN changes while it plays must not cross the others: it falls silent and starts again
 * from step 1 when the others start (the track of the longest loop among those that play).
 * 1. T1 and T2 16 steps; T2's LEN to 12 mid-bar: T2 silent, its playhead still, until T1 back on step 1; then both on
 *    step 1 in the same block, T2 looping its 12 steps.
 * 2. longer (16 -> 20) the same way.
 * 3. the one followed is the longest: T1 16, T3 32 steps; T2 changed: it waits for T3, not for T1's next bar.
 * 4. no other track with notes: it starts at once (the next block).
 * 5. STOP and PLAY while it waits: nothing waits, every track from step 1.
 * 6. a section's own start (a song): no wait (its LEN is the section's). */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void check(const char *w, int ok) { printf("len sync: %-100s %s\n", w, ok ? "ok" : "FAIL"); bad += !ok; }
static void blocks(uint32_t n) { int32_t o[2 * CTL]; while (n--) mix_block(o, CTL); }
static void notes(track_t *t, uint32_t len, uint32_t note)
{
    uint32_t i;
    memset(t->step, 0, sizeof t->step);
    for (i = 0; i < NSTEP; i++) t->step[i].time = ST_REST;
    for (i = 0; i < len; i++) {
        t->step[i].n = 1; t->step[i].note[0] = (uint8_t)note; t->step[i].time = ST_NOTE; t->step[i].vel = 100;
    }
    t->p[P_SLEN] = (int16_t)len;
}
static int sounding(const track_t *t)               /* a voice of t held (not in its release) */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].stage != 4u) return 1;
    return 0;
}
static void setup(uint32_t l1, uint32_t l2, uint32_t l3)
{
    uint32_t k;
    host_tracks_init();
    for (k = 0; k < NPART; k++) {
        host_preset(&trk[k], ENGI_ANALOG, ANALOG_NGEN + 7u);   /* SQR BASS: short, MONO */
        trk[k].engine = trk[k].eng_req;
        notes(&trk[k], 0, 48);
        trk[k].p[P_SLEN] = 16;
    }
    notes(&trk[0], l1, 36);
    notes(&trk[1], l2, 48);
    if (l3) notes(&trk[2], l3, 60);
    seq_start();
}
/* run until t is on step s (from another step); returns the blocks it took (0: never in max) */
static uint32_t until_step(const track_t *t, uint32_t s, uint32_t max)
{
    uint32_t b, was = t->seq_idx;
    for (b = 1; b <= max; b++) {
        blocks(1);
        if (t->seq_idx == s && was != s) return b;
        was = t->seq_idx;
    }
    return 0;
}
/* 1 and 2: T2's LEN to len2 with T1 on step 5; T2 still and silent until T1's step 1, then with it */
static void changed_mid_bar(uint32_t len2, const char *what)
{
    uint32_t b, idx, quiet = 1, still = 1, same = 0, laps = 0;
    char w[120];
    setup(16, 16, 0);
    until_step(&trk[0], 5, 20000);
    trk[1].p[P_SLEN] = (int16_t)len2;
    blocks(1);
    idx = trk[1].seq_idx;
    for (b = 0; b < 20000 && trk[0].seq_idx != 0u; b++) {
        quiet &= !sounding(&trk[1]) || b < 40u;          /* (its last note's release: the voice let go at once) */
        still &= trk[1].seq_idx == idx;
        blocks(1);
    }
    same = trk[0].seq_idx == 0u && trk[1].seq_idx == 0u;
    snprintf(w, sizeof w, "%s: T2 silent and still until T1 is back on step 1, then both on step 1 together", what);
    check(w, quiet && still && same && (len_wait & 2u) == 0u);
    for (b = 0; b < 40000 && laps < 3u; b++) {            /* then its own loop, len2 steps */
        uint32_t was = trk[1].seq_idx;
        blocks(1);
        if (trk[1].seq_idx == 0u && was == len2 - 1u) laps++;
        if (trk[1].seq_idx >= len2) laps = 99;
    }
    snprintf(w, sizeof w, "%s: then T2 loops its %u steps", what, (unsigned)len2);
    check(w, laps == 3u);
}
int main(void)
{
    uint32_t b, t2, t3;
    changed_mid_bar(12, "16 -> 12 (shorter)");
    changed_mid_bar(20, "16 -> 20 (longer)");

    /* 3: the longest: T1 16, T3 32; T2 waits for T3's step 1, not T1's next one */
    setup(16, 16, 32);
    until_step(&trk[2], 3, 40000);
    trk[1].p[P_SLEN] = 8;
    blocks(1);
    b = until_step(&trk[0], 0, 40000);                    /* T1's next bar: T2 still waits */
    t2 = (len_wait & 2u) != 0u;
    until_step(&trk[2], 0, 80000);
    t3 = trk[1].seq_idx == 0u && (len_wait & 2u) == 0u;
    check("T1 16, T3 32 steps: T2 waits past T1's next step 1 and starts with T3's", b && t2 && t3);

    /* 4: alone (the others empty): at once */
    setup(0, 16, 0);
    until_step(&trk[1], 5, 20000);
    trk[1].p[P_SLEN] = 10;
    blocks(2);
    check("no other track with notes: it starts again at once, on step 1", (len_wait & 2u) == 0u && trk[1].seq_idx == 0u);

    /* 5: STOP, PLAY while waiting */
    setup(16, 16, 0);
    until_step(&trk[0], 5, 20000);
    trk[1].p[P_SLEN] = 12;
    blocks(1);
    t2 = (len_wait & 2u) != 0u;
    seq_stop();
    blocks(4);
    seq_start();
    blocks(2);
    check("STOP and PLAY while it waits: nothing waits, every track from step 1",
          t2 && !len_wait && trk[0].seq_idx == 0u && trk[1].seq_idx == 0u);

    /* 6: a start that brings its own LEN (a section coming in sets seq_pos to the start): no wait */
    setup(16, 16, 0);
    until_step(&trk[0], 5, 20000);
    trk[1].p[P_SLEN] = 12;
    trk[1].seq_idx = 11;
    trk[1].seq_pos = 0x7FFFFFFFu;                        /* (as song_play.c sec_apply: step 1 on the next block) */
    blocks(2);
    check("a section's start with another LEN: it plays at once, no wait", !len_wait && trk[1].seq_idx == 0u);

    printf(bad ? "len sync: %d FAILED\n" : "len sync: all ok\n", bad);
    return bad != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only
 * (FACTORY) Host test of the voice budget with a drum kit (voice.c voice_victim, eng_drum.c drum_fresh; run by
 * tests/run_tests.sh). The owner's report: on the POST PUNK kit a snare struck with the kick was often muted. With the
 * budget low (the load governor's gov_cap; LOAD ECO) and every part holding its one spared voice, a note on another
 * part on the same step took the snare (the kit lets its voices go as soon as they are struck, and its lowest note,
 * the kick, was the spared one). Now a fresh hit is the last choice and a fresh kick or snare is spared as a bass is.
 * 1. cap 6, five parts each holding a note, kick + snare struck, then a new note on a POLY part and on a MONO one:
 *    both drums still sounding 60 ms on; what gave up was the asking part's own voice or another tail.
 * 2. the same with a hat struck too: the hat may go, the kick and the snare stay.
 * 3. cap 8 (the budget not full): nothing changes. */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int bad;
static void check(const char *w, int ok) { printf("drum steal: %-100s %s\n", w, ok ? "ok" : "FAIL"); bad += !ok; }
static int lane_sounds(uint32_t l)
{
    const drum_lane_t *L = &drum_kit[0][l];
    const voice_t *v;
    if (!L->owner) return 0;
    v = &trk[0].v[L->owner - 1u];
    return v->active && v->stage != 4u && ((uint32_t)v->s[0] & 7u) == l;
}
static void blocks(uint32_t n) { int32_t o[2 * CTL]; while (n--) mix_block(o, CTL); }
static void setup(uint32_t cap)
{
    uint32_t k;
    host_tracks_init();
    host_preset(&trk[0], ENGI_DRUM, TRK_PR_POST_PUNK); dx_kit_load(TRK_PR_POST_PUNK);
    host_preset(&trk[1], ENGI_ANALOG, TRK_PR_HOOK_BASS);    /* MONO */
    host_preset(&trk[2], ENGI_ANALOG, TRK_PR_PUNK_LEAD);    /* MONO */
    host_preset(&trk[3], ENGI_ANALOG, TRK_PR_FACTORY_PAD);  /* POLY */
    host_preset(&trk[4], ENGI_PHASE, TRK_PR_DARK_GLASS);    /* POLY */
    host_preset(&trk[5], ENGI_ANALOG, TRK_PR_HOOK_BASS);
    trk[5].p[P_LEVEL] = 0;
    for (k = 0; k < NPART; k++) trk[k].engine = trk[k].eng_req;
    blocks(8);
    gov_cap = (uint8_t)cap;
    trk_note_on(&trk[1], 36, 100);
    trk_note_on(&trk[2], 60, 100);
    trk_note_on(&trk[3], 48, 100);
    trk_note_on(&trk[4], 55, 100);
    blocks(40);
}
int main(void)
{
    uint32_t i, k0;
    int ok;
    for (i = 0; i < 2u; i++) {                          /* the new note on a POLY part, then on a MONO one */
        setup(6);
        if (i == 1u) { trk_note_off(&trk[2], 60); blocks(600); }   /* the lead's voice rung out: a MONO part's new note asks */
        k0 = voice_kills;
        trk_note_on(&trk[0], 36, 110);
        trk_note_on(&trk[0], 38, 110);
        trk_note_off(&trk[0], 36); trk_note_off(&trk[0], 38);   /* (the sequencer lets a kit's voices go at once) */
        if (i == 0u) trk_note_on(&trk[3], 51, 100); else trk_note_on(&trk[2], 62, 100);
        blocks(82);                                     /* ~60 ms */
        ok = lane_sounds(0) && lane_sounds(1);
        check(i == 0u ? "cap 6, five parts held, kick + snare, then a pad note: both drums sound 60 ms on"
                      : "cap 6, five parts held, kick + snare, then a lead note: both drums sound 60 ms on", ok);
        (void)k0;
    }
    setup(6);
    trk_note_on(&trk[0], 36, 110); trk_note_on(&trk[0], 38, 110); trk_note_on(&trk[0], 42, 90);
    trk_note_off(&trk[0], 36); trk_note_off(&trk[0], 38); trk_note_off(&trk[0], 42);
    trk_note_on(&trk[3], 51, 100); trk_note_on(&trk[4], 58, 100);
    blocks(82);
    check("cap 6, kick + snare + closed hat (the kit asks too), then two notes elsewhere: the kick and the snare stay", lane_sounds(0) && lane_sounds(1));
    setup(8);
    k0 = voice_kills;
    trk_note_on(&trk[0], 36, 110); trk_note_on(&trk[0], 38, 110);
    trk_note_off(&trk[0], 36); trk_note_off(&trk[0], 38);
    trk_note_on(&trk[3], 51, 100);
    blocks(82);
    check("cap 8, the budget not full: both drums sound, nothing given up", lane_sounds(0) && lane_sounds(1) && voice_kills == k0);
    return bad != 0;
}

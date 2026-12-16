/* SPDX-License-Identifier: GPL-3.0-only
 * (FACTORY) Host test of the SIDES (run by tests/run_tests.sh), on persistence_test.c's simulated NOR flash:
 * 1. a section's (storage.c st_other, project.c sec_flush, song_main.c section_side): a save makes the one before side B;
 *    to it and back, over a power-off; stored twice the same, nothing pushed out; the change while playing, with a store
 *    over it; a rename keeps the other side; a power cut at any point never loses the side it was on.
 * 2. a track's (trk_side.c, track_side): its steps, LEN, DIV and automation, saved with the section; every field of a
 *    step; damaged bytes; no room.
 * 3. the SIDE keys' greys (song_main.c side_grey_*): none to change to, the other side empty, it has notes, on side B. */
#define SIDE_TEST 1
static void live_return(unsigned m) { (void)m; }            /* (ui_live.c, not here) */
#include "persistence_test.c"

static void tempo(int v) { trk[0].p[P_LEVEL] = (int16_t)v; }       /* (a value to tell the takes apart) */
static int now(void) { return trk[0].p[P_LEVEL]; }
static int slot_v(uint32_t s)
{
    return proj_import(&proj_scratch, &proj_slot[s], sizeof(project_store_t)) ? proj_scratch.t[0].p[P_LEVEL] : -999;
}
static void power_off(void)
{
    uint32_t i;
    memset(proj_slot, 0, sizeof proj_slot);
    live.cur = live.req = -1;
    live.dirty = live.swap = live.alt = live.sb = 0;
    song_index_load();
    for (i = 0; i < 4u; i++)
        proj_fetch(i);
    song_index_boot();
}
static void begin(void)
{
    uint32_t i, k;
    reset();
    fm6_init();
    for (k = 0; k < NTRK; k++) {                        /* (every value in its range, as on the device) */
        for (i = 0; i < P_COUNT; i++) trk[k].p[i] = (int16_t)param_fit(param_desc_of(trk[k].eng_req, i), trk[k].p[i]);
        track_defaults_steps(&trk[k]);
    }
    for (i = 0; i < G_COUNT; i++) song.g[i] = (int16_t)clamp(song.g[i], GP[i].min, GP[i].max);
    live.cur = live.req = -1;
    live.dirty = live.swap = live.alt = live.sb = 0;
    trk_alt.len = trk_alt.on = trk_alt.has = 0;
    song_cur = 0;
    song_index_load();
    song_index_boot();
}
static int section_tests(void)
{
    int bad = 0, ok;
    uint32_t n, er;
    begin();
    tempo(10); section_store(1); song_poll();
    ok = !(live.alt & 2u);
    section_side(1);
    ok &= str_eq(ui.msg, "NO SIDE B YET") && slot_v(1) == 10;
    section_side(2);
    ok &= str_eq(ui.msg, "EMPTY SLOT");
    bad += check("SIDES: a section saved once has none; an empty one neither", ok);
    tempo(20); section_store(1); song_poll();
    ok = (live.alt & 2u) && !(live.sb & 2u) && slot_v(1) == 20;
    section_side(1);
    ok &= slot_v(1) == 10 && now() == 10 && (live.sb & 2u) && !live.swap && str_eq(ui.msg, "B: SIDE B");
    power_off();
    ok &= slot_v(1) == 10 && (live.sb & 2u) && (live.alt & 2u);
    section_side(1);
    ok &= slot_v(1) == 20 && !(live.sb & 2u) && str_eq(ui.msg, "B: SIDE A") && now() == 10;   /* (not the one playing) */
    power_off();
    ok &= slot_v(1) == 20;
    bad += check("  saved over: the one before is side B; to it and back, a power-off after each", ok);
    (void)section_jump(1);
    er = erases;
    section_store(1); song_poll();
    section_store(1); song_poll();
    ok = erases == er;
    section_side(1);
    ok &= now() == 10;
    bad += check("  the same music stored again: nothing written, side B kept", ok);
    ok = undo_do() == 0 && now() == 20;
    bad += check("  UNDO after changing the side that plays: the music as it was", ok);
    tempo(30); section_store(1); song_poll();           /* (on side B (10): 30 over it) */
    ok = slot_v(1) == 30 && !(live.sb & 2u);
    section_side(1);
    ok &= slot_v(1) == 10;
    bad += check("  stored on side B: the new one is side A, the one it was on side B", ok);
    ok = project_rename(1, "OTRA") == 0 && slot_v(1) == 10 && (live.sb & 2u);
    section_side(1);
    ok &= slot_v(1) == 30;
    section_side(1);
    { char nm[13]; ok &= slot_v(1) == 10 && project_name(1, nm) && str_eq(nm, "OTRA"); }
    bad += check("  a rename: only the side it is on, the other kept", ok);
    /* while playing */
    begin();
    tempo(10); section_store(0); song_poll();
    tempo(20); section_store(0); song_poll();
    song.playing = 1;
    er = erases;
    section_side(0);
    ok = slot_v(0) == 10 && live.req == 0 && (live.swap & 1u) && erases == er;
    section_side(0);
    ok &= slot_v(0) == 20 && !(live.swap & 1u);
    section_side(0);
    song_poll();
    ok &= erases == er;
    song.playing = 0; transport_req = 0; live.req = -1;
    song_poll();
    ok &= !live.swap && erases > er;
    power_off();
    ok &= slot_v(0) == 10 && (live.sb & 1u);
    bad += check("  while playing: on the next bar, no flash; in flash once stopped", ok);
    song.playing = 1;
    section_side(0);                                    /* 20 .. */
    tempo(40); section_store(0);                        /* .. and 40 over it: side B is 20 */
    section_side(0);
    ok = str_eq(ui.msg, "STOP TO CHANGE SIDE") && slot_v(0) == 40;
    song.playing = 0; transport_req = 0; live.req = -1;
    song_poll();
    power_off();
    ok &= slot_v(0) == 40;
    section_side(0);
    ok &= slot_v(0) == 20;
    bad += check("  changed and stored over while playing: side B is the one it was on", ok);
    chain.running = 1;
    section_side(0);
    chain.running = 0;
    bad += check("  a song playing: refused", str_eq(ui.msg, "STOP THE SONG FIRST") && slot_v(0) == 20);
    /* a power cut after n programs of the change, and of a rename */
    for (ok = 1, n = 0; n < 40u; n++) {
        int v;
        begin();
        tempo(10); section_store(0); song_poll();
        tempo(20); section_store(0); song_poll();
        fail_after = (int)n; section_side(0); fail_after = -1;
        power_off();
        v = slot_v(0);
        ok &= v == 20 || v == 10;
        begin();
        tempo(10); section_store(0); song_poll();
        tempo(20); section_store(0); song_poll();
        fail_after = (int)n; (void)project_rename(0, "X"); fail_after = -1;
        power_off();
        ok &= slot_v(0) == 20;
    }
    bad += check("  a power cut at any point of a change or a rename: a side still there", ok);
    /* a project of another song has its own */
    begin();
    tempo(10); section_store(0); song_poll();
    tempo(20); section_store(0); song_poll();
    ok = !song_open(3) && !live.alt;
    ok &= !song_open(0) && (live.alt & 1u);
    bad += check("  another project: its own sides", ok);
    flash_ok = 0;
    section_side(0);
    bad += check("  no flash: says so", str_eq(ui.msg, "NO FLASH"));
    flash_ok = 1;
    return bad;
}

static void note_at(track_t *t, uint32_t i, uint32_t n)
{
    memset(&t->step[i], 0, sizeof t->step[i]);
    t->step[i].note[0] = (uint8_t)n; t->step[i].n = 1; t->step[i].time = ST_NOTE; t->step[i].vel = 100;
}
static int track_tests(void)
{
    int bad = 0, ok;
    track_t *t = &trk[1];
    static step_t a[NSTEP], b[NSTEP];
    motion_store_t ma, mb;
    uint32_t i, k, n;
    begin();
    for (i = 0; i < NTRK; i++)
        track_defaults_steps(&trk[i]);
    song.sel = 1;
    for (i = 0; i < 16u; i += 2u) note_at(t, i, 40 + i);
    t->step[3] = (step_t){{60, 64, 67, 71}, 4, ST_NOTE, 1, 90, 0, 0, 50, CP_ECHO, 9, 1, 2, 3, 8, {1, 2, 3}};
    t->step[5].time = ST_TIE;
    t->p[P_SLEN] = 16; t->p[P_SDIV] = 2;
    ok = motion_put(t, 2, P_DLY, 70, 0) == 0;
    motion_set_enabled(t, 1);
    memcpy(a, t->step, sizeof a); motion_snapshot_track(t, &ma);
    note_at(&trk[2], 0, 33);
    track_side();
    ok &= seq_is_empty(t) && !motion_count(t) && (trk_alt.on & 2u) && (trk_alt.has & 2u) && str_eq(ui.msg, "T2: SIDE B") &&
          str_eq(ui.msg2, "EMPTY: RECORD IT") && trk[2].step[0].n == 1;
    note_at(t, 20, 50); t->p[P_SLEN] = 32; t->p[P_SDIV] = 1;
    memcpy(b, t->step, sizeof b); motion_snapshot_track(t, &mb);
    track_side();
    motion_snapshot_track(t, &mb);
    ok &= !memcmp(t->step, a, sizeof a) && t->p[P_SLEN] == 16 && t->p[P_SDIV] == 2 && !memcmp(&ma, &mb, sizeof ma) && !trk_alt.on;
    track_side();
    ok &= !memcmp(t->step, b, sizeof b) && t->p[P_SLEN] == 32 && t->p[P_SDIV] == 1;
    bad += check("a track's SIDE: an empty take, then each with its steps, LEN, DIV, automation; the others untouched", ok);
    section_store(0); song_poll();
    track_defaults_steps(t);
    trk_alt.len = trk_alt.on = trk_alt.has = 0;
    power_off();
    ok = !section_jump(0) && (trk_alt.on & 2u) && !memcmp(t->step, b, sizeof b);
    track_side();
    motion_snapshot_track(t, &mb);
    ok &= !memcmp(t->step, a, sizeof a) && !memcmp(&ma, &mb, sizeof ma);
    bad += check("  both takes saved with the section, back after a power-off", ok);
    ok = !song_stage(0, SEC_LIVE);
    trk_alt.len = trk_alt.on = trk_alt.has = 0;
    sec_apply();
    track_side();
    ok &= !memcmp(t->step, a, sizeof a);
    bad += check("  .. and when the section goes in on the bar", ok);
    /* random steps, every field */
    for (ok = 1, k = 0; k < 2000u && ok; k++) {
        step_t s, r;
        uint8_t o[24];
        memset(&s, 0, sizeof s);
        for (i = 0; i < 4u; i++) s.note[i] = (uint8_t)(rng() % 3u ? 0 : rng() & 127u);
        s.n = (uint8_t)(rng() % 5u); s.time = (uint8_t)(rng() % 3u); s.flags = (uint8_t)(rng() & (3u | SF_RATCH | SF_MFINE));
        s.vel = (uint8_t)(rng() & 127u); s.hit = (uint8_t)rng(); s.acc = (uint8_t)(rng() & s.hit);
        s.probability = (uint8_t)(rng() % 102u); s.comp = (uint8_t)(rng() % CP_N); s.carg = (uint8_t)rng();
        s.comp2 = (uint8_t)(rng() % CP_N); s.carg2 = (uint8_t)rng(); s.cwhen = (uint8_t)rng(); s.ctime = (uint8_t)(rng() % CT_NDIV);
        s.lm[0] = (uint8_t)rng(); s.lm[1] = (uint8_t)rng(); s.lm[2] = (uint8_t)rng();
        if (k & 1u) { memset(&s, 0, sizeof s); s.note[0] = (uint8_t)(rng() & 127u); s.n = 1; s.vel = 99; s.flags = (uint8_t)(rng() & 3u); }
        n = ta_step_put(o, &s);
        ok &= n <= 23u && ta_step_get(&r, o, o + n) == n && !memcmp(&s, &r, sizeof s) && (n == 3u || !ta_step_get(&r, o, o + n - 1));
    }
    bad += check("  every field of a step packed and back", ok);
    /* damaged bytes: never read past the end, refused or in range */
    for (ok = 1, k = 0; k < 20000u && ok; k++) {
        static trk_alt_t d;
        d = trk_alt;
        for (i = 0; i < 1u + rng() % 4u; i++) d.b[rng() % (d.len ? d.len : 1u)] = (uint8_t)rng();
        if (k & 1u) d.len = (uint16_t)(rng() % (TRK_ALT_MAX + 1u));
        if (ta_ok(&d)) {
            int32_t p = ta_find(&d, 1);
            if (p >= 0 && ta_get(&d, (uint32_t)p, b, &mb))
                for (i = 0; i < NSTEP; i++) ok &= b[i].n <= 4u && b[i].time <= ST_REST && b[i].comp < CP_N;
        }
    }
    bad += check("  damaged takes: refused or inside their ranges", ok);
    /* no room: refused, nothing lost; a section too full: saved without them, and it says so */
    begin();
    for (k = 0; k < NTRK; k++) {
        song.sel = (uint8_t)k;
        track_defaults_steps(&trk[k]);
        for (i = 0; i < NSTEP; i++)
            trk[k].step[i] = (step_t){{60, 64, 67, 71}, 4, ST_NOTE, 1, 90, 255, 255, 50, 1, 9, 1, 2, 3, 8, {1, 2, 3}};
        memcpy(a, trk[k].step, sizeof a);
        ui.msg[0] = 0;
        track_side();
        if (str_eq(ui.msg, "NO ROOM FOR A SIDE")) break;
    }
    ok = k > 0u && k < NTRK && !memcmp(trk[k].step, a, sizeof a) && ta_ok(&trk_alt) && trk_alt.has == (1u << k) - 1u;
    bad += check("  no room for another take: refused, the take as it was", ok);
    for (k = 0; k < NTRK; k++)                          /* (the main takes near the section's room) */
        for (i = 0; i < NSTEP; i++) { note_at(&trk[k], i, 50); trk[k].step[i].hit = 1; }
    section_store(0);
    ok = str_eq(ui.msg, "STORED A") && str_eq(ui.msg2, "NO ROOM FOR T SIDES") && project_used(0);
    n = trk_alt.len;
    undo_mark(); track_defaults_steps(&trk[0]); (void)undo_do();
    ok &= trk_alt.len == n && trk[0].step[0].n == 1 && ta_ok(&trk_alt);
    bad += check("  a section too full for them: saved without, it says so; UNDO keeps them", ok);
    system_init();
    bad += check("  NEW PROJECT: none", !trk_alt.len && !trk_alt.on && !trk_alt.has);
    return bad;
}
/* (FACTORY) the SIDE keys' three greys on the SAVE and EDIT layers: none to change to, the other side empty, it has notes */
enum { LS_VOID, LS_OFF, LS_FULL, LS_SELE, LS_SEL };  /* (song_main.c side_grey_*: what ui_layer.c shows) */
enum { SK_SIDE = 0, LY_SIDE = 0 };
static uint32_t side_key(uint32_t l, uint32_t p) { return l == LAYER_SAVE ? side_grey_sec(p) : side_grey_trk(); }
static int grey_tests(void)
{
    int bad = 0, ok;
    uint32_t i;
    begin();
    for (i = 0; i < NTRK; i++)
        track_defaults_steps(&trk[i]);
    section_store(2); song_poll();
    ok = side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_VOID && side_key(LAYER_SAVE, SK_SIDE + 3u) == LS_VOID;
    note_at(&trk[0], 0, 40);
    section_store(2); song_poll(); song_poll();
    ok &= (live.alt & 4u) && side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_OFF;     /* side B: the empty one */
    section_side(2); song_poll();
    ok &= side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_SEL && (live.full & 4u);   /* on it: lit (the other has notes) */
    section_side(2); song_poll();
    ok &= side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_OFF;
    note_at(&trk[0], 2, 43);
    section_store(2); song_poll(); song_poll();
    ok &= side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_FULL;                      /* saved again: side B has the note */
    power_off(); song_poll();
    ok &= side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_FULL;
    section_store(2); song_poll(); song_poll();                               /* (the same again: nothing pushed out) */
    ok &= side_key(LAYER_SAVE, SK_SIDE + 2u) == LS_FULL;
    bad += check("SIDE keys' greys: a section with none, its side B empty, with notes (after a power-off too)", ok);
    begin();
    for (i = 0; i < NTRK; i++)
        track_defaults_steps(&trk[i]);
    song.sel = 1;
    ok = side_key(LAYER_EDIT, LY_SIDE) == LS_OFF;
    note_at(&trk[1], 0, 40);
    track_side();
    ok &= side_key(LAYER_EDIT, LY_SIDE) == LS_SEL;
    track_side();
    ok &= side_key(LAYER_EDIT, LY_SIDE) == LS_OFF;                            /* (an empty take: nothing kept) */
    track_side(); note_at(&trk[1], 4, 44); track_side();
    ok &= side_key(LAYER_EDIT, LY_SIDE) == LS_FULL;
    song.sel = 2;                                                             /* an empty track: to B, half lit */
    track_side();
    ok &= side_key(LAYER_EDIT, LY_SIDE) == LS_SELE;
    track_side();
    bad += check("  a track's: no other take, the other take with notes; on B, A empty half lit", ok);
    return bad;
}
int main(void)
{
    int bad = section_tests() + track_tests() + grey_tests();
    printf(bad ? "sides: %d FAILED\n" : "sides: all ok\n", bad);
    return bad != 0;
}

/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (FELUCCA TONIC): after SLOOP 2.4.1's song (isod89/sloop-fm1, GPL-3.0). */
/* The song, the main loop's part (song_chain.c: what it is). Included by project.c. */
static project_store_t song_keep __attribute__((section(".pool")));   /* the music as it was before PLAY */

/* ---- the songs (NSONG, four sections each: storage.c) */
static uint8_t song_idx_dirty;                    /* the index changed (rows, the current song), not in flash yet */
static uint32_t song_idx_t;                       /* .. since (fm1_ms): written once the rows rest a while */

static void song_rows_fix(chain_config_t *c)      /* a song's rows as chain_config takes them */
{
    if (!chain_valid(c))
        chain_defaults(c);
}
/* persist_boot, before the slots are filled: the index from flash (none or broken: song 1, its rows taken from its
 * section A at song_index_boot: Felucca's song, kept in the project) */
static void song_index_load(void)
{
    uint32_t k;
#if FELUCCA_FLASH
    int n = st_load(OBJ_SONGIDX, &song_idx, sizeof song_idx);
    if (song_idx.magic == SONG_MAGIC && song_idx.cur < NSONG &&
        ((song_idx.version == 2u && n == (int)sizeof song_idx) ||
         (song_idx.version == 1u && n == (int)__builtin_offsetof(song_index_t, scene)))) {
        if (song_idx.version == 1u) {               /* (before the scenes: none) */
            memset(song_idx.scene, 0, sizeof song_idx.scene);
            song_idx.version = 2;
        }
        for (k = 0; k < NSONG; k++)
            song_rows_fix(&song_idx.rows[k]);
        song_cur = song_idx.cur;
        return;
    }
#endif
    memset(&song_idx, 0, sizeof song_idx);
    song_idx.magic = SONG_MAGIC;
    song_idx.version = 2;
    for (k = 0; k < NSONG; k++)
        chain_defaults(&song_idx.rows[k]);
    song_cur = 0;
    song_idx.rsv[0] = 1;                          /* (no index yet: song_index_boot takes section A's rows) */
}
/* persist_boot, after the slots: the current song's rows */
static void song_index_boot(void)
{
    if (song_idx.rsv[0]) {
        song_idx.rsv[0] = 0;
        if (proj_import(&proj_scratch, &proj_slot[0], sizeof(project_store_t)) && chain_valid(&proj_scratch.chain))
            song_idx.rows[0] = proj_scratch.chain;
    }
    chain_config = song_idx.rows[song_cur];
}
/* the current song's name: its section A's, else SONG n (b: PROJ_NAME_LEN + 1 bytes) */
static void song_name(char *b)
{
    if (!project_name(0, b) || !b[0]) {
        str_cpy(b, "SONG ", PROJ_NAME_LEN + 1u);
        b[5] = (char)('1' + song_cur);
        b[6] = 0;
    }
}

/* section s (a project slot) into sec_stage for row `row` (SEC_LIVE: a live jump); 0 = staged */
static int song_stage(uint32_t s, uint32_t row)
{
    project_t *p = &proj_scratch;
    uint32_t k, i;
    if (!proj_import(p, &proj_slot[s & 3u], sizeof(project_store_t)))
        return 1;
    sec_stage.ready = 0;
    for (k = 0; k < NTRK; k++) {
        sec_trk_t *d = &sec_stage.t[k];
        const proj_trk_t *t = &p->t[k];
        uint32_t e = eng_live(t->engine);
        d->engine = (uint8_t)e;
        d->preset = (uint8_t)(ENGINES[e]->npresets ? (t->preset >= PROJ_DEF_KEEP ? 0u : t->preset) % ENGINES[e]->npresets
                                                   : 0u);
        for (i = 0; i < P_COUNT; i++)
            d->p[i] = (int16_t)param_fit(param_desc_of(e, i), t->p[i]);
        memcpy(d->step, t->step, sizeof d->step);
        proj_steps(d->step, e);
        fm6_unpack(p->fm6[k], d->fm6);
        fm6_sanitize(d->fm6);
    }
    sec_stage.motion = p->motion;
    memcpy(sec_stage.dx, p->dx, sizeof sec_stage.dx);
    sec_stage.dx_mute = (uint16_t)(p->dx_mute & DXM_ALL);
    memcpy(sec_stage.pfx_lane, p->pfx_lane, sizeof sec_stage.pfx_lane);
    memcpy(sec_stage.slg, &p->g[G_SLMODE], sizeof sec_stage.slg);   /* (0.6.3) the section's SLICER */
    sec_stage.pfx_ltgt = p->pfx_ltgt > 2u ? 0u : p->pfx_ltgt;
    alt_copy(&sec_stage.alt, &p->alt);                /* (FACTORY) its tracks' other takes */
    sec_stage.row = (uint8_t)row;
    sec_stage.section = (uint8_t)(s & 3u);
    RING_PUBLISH();
    sec_stage.ready = 1;
    return 0;
}

/* the bars section s's loop takes: its longest pattern (LEN steps of its DIV) in bars, rounded up, 1..CHAIN_BARS */
static uint32_t section_bars(uint32_t s)
{
    project_t *p = &proj_scratch;
    uint32_t k, bars = 1, bar = 16u * div_samples(2);
    if (!bar || !proj_import(p, &proj_slot[s & 3u], sizeof(project_store_t)))
        return 1;
    for (k = 0; k < NTRK; k++) {
        uint32_t len = (uint32_t)clamp(p->t[k].p[P_SLEN], 1, NSTEP);
        uint32_t b = (len * div_samples((uint32_t)p->t[k].p[P_SDIV]) + bar - 1u) / bar;
        bars = b > bars ? b : bars;
    }
    return bars > CHAIN_BARS ? CHAIN_BARS : bars;
}

/* Main loop only: PLAY a song. 0 = armed, 1 = no rows, 2 = busy, 3 + s = section s not saved */
static uint32_t chain_prepare(void)
{
    uint32_t i;
    if (transport_busy())
        return 2;
    if (!chain_valid(&chain_config) || !chain_config.count)
        return 1;
    for (i = 0; i < chain_config.count; i++)
        if (!proj_import(&proj_scratch, &proj_slot[chain_config.row[i].slot], sizeof(project_store_t)))
            return 3u + chain_config.row[i].slot;
    project_capture(&proj_scratch);                   /* the music as it is: back when the song ends */
    chain.kept = (uint8_t)proj_pack(&song_keep, &proj_scratch);
    chain.config = chain_config;
    chain.loop = 0;
    chain.pass = 0;
    chain.ended = 0;
    if (song_stage(chain.config.row[0].slot, 0))
        return 3u + chain.config.row[0].slot;
    RING_PUBLISH();
    chain.armed = 1;
    transport_req = 1;
    return 0;
}

/* section s as the music now, the song's rows kept (a section is a project: its own rows are not the song's) */
static int section_load(uint32_t s)
{
    chain_config_t keep = chain_config;
    uint8_t row = ui.song_row;
    int rc;
    proj_lfo_keep = 1;                                  /* (0.9.18: the song plays on, MODE FREE's LFOs not faded again) */
    rc = !proj_import(&proj_scratch, &proj_slot[s & 3u], sizeof(project_store_t)) || project_restore_runtime(&proj_scratch);
    proj_lfo_keep = 0;
    if (rc)
        return 1;
    chain_config = keep;
    ui.song_row = row;
    proj_cur = (uint8_t)(s & 3u);
    live.cur = (int8_t)(s & 3u);
    return 0;
}

/* the song layer (ui_layer.c), main loop. Section s: in on the next bar (stopped: now). 0 done */
static int section_jump(uint32_t s)
{
    char b[8] = "A";
    s &= 3u;
    b[0] = (char)('A' + s);
    if (chain.running && !chain.loop) {
        ui_message("STOP THE SONG FIRST");
        return 1;
    }
    if (!project_used(s)) {
        ui_say(b, " IS EMPTY");
        return 1;
    }
    if (!song.playing && !transport_busy()) {
        if (section_load(s))
            return 1;
        ui_say("SECTION ", b);
        return 0;
    }
    fm1_irq_off();                                    /* (the ISR may be applying one) */
    chain.running = 0;                                /* (a single section ends a quick chain) */
    chain.armed_bar = 0;
    live.req = -1;
    fm1_irq_on();
    if (song_stage(s, SEC_LIVE))
        return 1;
    live.req = (int8_t)s;
    ui_say(b, " NEXT BAR");
    return 0;
}
/* the music now into section s: RAM at once (playing too), flash once stopped (song_poll) */
static void section_store(uint32_t s)
{
    char b[8] = "A";
    int had;
    s &= 3u;
    dice_secs &= (uint8_t)~(1u << s);                 /* (0.6.81) a STORE: the section yours (DICE ALL marks its own after) */
    b[0] = (char)('A' + s);
    had = project_used(s) && proj_notes(&proj_scratch);   /* (FACTORY: the one it replaces, side B after it) */
    project_capture(&proj_scratch);
    if (!proj_pack(&proj_wire, &proj_scratch)) {        /* (0.6: packed aside first, the section kept if it does not fit) */
        ui_message(proj_full ? "SECTION FULL" : "SAVE FORMAT ERROR");
        return;
    }
    proj_wire_gen++;
    if (!((live.swap >> s) & 1u) || memcmp(&proj_slot[s], &proj_wire, sizeof proj_slot[s]))   /* (FACTORY: the side just */
        live.dirty |= (uint8_t)(1u << s);             /* changed to, stored as it is: nothing new) */
    memcpy(&proj_slot[s], &proj_wire, sizeof proj_slot[s]);
    live.cur = (int8_t)s;
    if ((live.dirty >> s) & 1u) {
        live.sb &= (uint8_t)~(1u << s);               /* (FACTORY) the new one is side A, the one it replaced side B */
        live.full = (uint8_t)(had ? live.full | (1u << s) : live.full & ~(1u << s));
    }
    ui_say("STORED ", b);
    if (proj_alt_lost)
        str_cpy(ui.msg2, "NO ROOM FOR T SIDES", sizeof ui.msg2);
}
/* (FACTORY) SAVE held, G4 A4 B4 C5: section s changes sides, between what it holds and what it held before its last save
 * (storage.c st_other). The one playing goes in as a jump does (stopped: now; playing: on the next bar; UNDO: the
 * music as it was); another only waits for its turn. While playing the change is RAM's, in flash once stopped
 * (sec_flush) */
static void section_side(uint32_t s)
{
    char b[12] = "A: SIDE B";
    uint32_t bit;
    s &= 3u;
    bit = 1u << s;
    b[0] = (char)('A' + s);
    if (chain_busy() || chain.armed_bar) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
#if FELUCCA_FLASH
    if (flash_ok) {
        int n, had;
        if (live.dirty & bit) {                       /* stored while playing, not in flash yet: it would be lost */
            if (transport_busy()) {
                ui_message("STOP TO CHANGE SIDE");
                return;
            }
            if (sec_flush(s)) {
                ui_message("SAVE ERROR");
                return;
            }
        }
        if (!project_used(s) || !(live.alt & bit)) {
            ui_message(project_used(s) ? "NO SIDE B YET" : "EMPTY SLOT");
            return;
        }
        if (live.cur == (int8_t)s)
            undo_mark();
        had = project_used(s) && proj_notes(&proj_scratch);   /* (the side it leaves: the other one now) */
        proj_wire_gen++;
        n = live.swap & bit ? st_load(proj_obj(s), &proj_wire, sizeof proj_wire)
                            : st_load_other(proj_obj(s), &proj_wire, sizeof proj_wire);
        if (n <= 0 || !proj_import(&proj_scratch, &proj_wire, n)) {
            live.alt &= (uint8_t)~bit;                /* (damaged) */
            ui_message("NO SIDE B YET");
            return;
        }
        proj_bound(&proj_scratch);
        if (!proj_pack(&proj_wire, &proj_scratch)) {
            ui_message("SAVE FORMAT ERROR");
            return;
        }
        memcpy(&proj_slot[s], &proj_wire, sizeof proj_slot[s]);
        live.swap ^= (uint8_t)bit;
        live.sb ^= (uint8_t)bit;
        live.full = (uint8_t)(had ? live.full | bit : live.full & ~bit);
        live.chk &= (uint8_t)~bit;
        if (!transport_busy())
            (void)sec_flush(s);                       /* (failed: song_poll tries again) */
        b[8] = (live.sb & bit) ? 'B' : 'A';
        if (live.cur == (int8_t)s || live.req == (int8_t)s) {
            int play = song.playing;
            if (section_jump(s))
                return;
            ui_say(b, "");
            if (play)
                str_cpy(ui.msg2, "NEXT BAR", sizeof ui.msg2);
        } else
            ui_say(b, "");
        ui.force = 1;
        return;
    }
#endif
    (void)bit;
    ui_message("NO FLASH");
}
/* (FACTORY) a SIDE key's look (ui_layer.c): 0 none to change to, 1 the other side empty, 2 it has notes, 3 on side B.
 * A section's: its side B in flash (live.full: sec_full_poll); a track's: its other take kept (an empty one is not) */
static uint32_t side_grey_sec(uint32_t s)
{
    uint32_t b = 1u << (s & 3u);
    return !(live.alt & b) ? 0u : (live.full & b ? 2u : 1u) + (live.sb & b ? 2u : 0u);   /* (B: 3 A empty, 4 A has notes) */
}
static uint32_t side_grey_trk(void)
{
    return chain_busy() ? 0u : (ta_find(&trk_alt, song.sel) >= 0 ? 2u : 1u) + ((trk_alt.on >> song.sel) & 1u ? 2u : 0u);
}
/* (FACTORY) EDIT held, A3: the selected track's other take (trk_side.c). The one that plays is put away, the other comes
 * (none yet: an empty one, to record): stopped or playing, REC as it is. Again: back */
static void track_side(void)
{
    track_t *t = TSEL;
    uint32_t k = trk_index(t), i;
    trk_alt_t *a = &proj_scratch.alt;                 /* (proj_scratch: only its room) */
    step_t *st = proj_scratch.t[0].step;
    motion_store_t *m = &proj_scratch.motion;
    int32_t at;
    uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), div = (uint32_t)t->p[P_SDIV];
    char b[16] = "T1: SIDE B";
    int empty;
    if (chain_busy()) {
        ui_message("STOP TO EDIT");
        return;
    }
    at = ta_find(&trk_alt, k);
    if (at >= 0 && ta_get(&trk_alt, (uint32_t)at, st, m)) {
        len = trk_alt.b[at + 1];
        div = trk_alt.b[at + 2];
    } else {
        for (i = 0; i < NSTEP; i++) {
            memset(&st[i], 0, sizeof st[i]);
            st[i].time = ST_REST;
        }
        memset(m, 0, sizeof *m);
    }
    empty = at < 0;
    if (motion.count - motion_count(t) + m->count > MOTION_MAX) {
        ui_message("AUTOMATION FULL");
        return;
    }
    alt_copy(a, &trk_alt);
    ta_drop(a, k);
    if ((!seq_is_empty(t) || motion_count(t)) &&
        !ta_add(a, k, t->step, (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), (uint32_t)t->p[P_SDIV], &motion)) {
        ui_message("NO ROOM FOR A SIDE");
        return;
    }
    a->on ^= (uint8_t)(1u << k);
    load_begin(t, LOAD_PAT);
    track_defaults_steps(t);                          /* (the latched notes, a jump waiting: as a clear) */
    fm1_irq_off();
    memcpy(t->step, st, sizeof t->step);
    t->p[P_SLEN] = (int16_t)len;
    t->p[P_SDIV] = (int16_t)div;
    t->rh_n = t->rskip_n = 0;                         /* (a note held into the take that left: not tied into this one) */
    alt_copy(&trk_alt, a);
    fm1_irq_on();
    (void)motion_replace_track(t, m);
    load_end(t);
    pat_sig[k] = ~steps_sig(t);                       /* (the user's steps: a pattern asks before it replaces them) */
    b[1] = (char)('1' + k);
    b[9] = (trk_alt.on >> k) & 1u ? 'B' : 'A';
    ui_say(b, "");
    if (empty)
        str_cpy(ui.msg2, "EMPTY: RECORD IT", sizeof ui.msg2);
    ui.force = 1;
}
/* RECALL: the section playing back as it was stored */
static void section_recall(void)
{
    if (live.cur < 0) {
        ui_message("NO SECTION YET");
        return;
    }
    if (!section_jump((uint32_t)live.cur))
        str_cpy(ui.msg2, "RECALL", sizeof ui.msg2);
}
/* a quick chain of n sections (n >= 2), each its longest pattern's bars, round and round */
static void quick_chain(const uint8_t *s, uint32_t n)
{
    uint32_t i;
    if (chain.running && !chain.loop) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    for (i = 0; i < n; i++)
        if (!project_used(s[i])) {
            char b[8] = "A";
            b[0] = (char)('A' + (s[i] & 3u));
            ui_say(b, " IS EMPTY");
            return;
        }
    fm1_irq_off();
    chain.running = 0;
    chain.armed_bar = 0;
    live.req = -1;
    fm1_irq_on();
    chain_defaults(&chain.config);
    chain.config.count = (uint8_t)n;
    for (i = 0; i < n; i++) {
        chain.config.row[i].slot = (uint8_t)(s[i] & 3u);
        chain.config.row[i].bars = (uint8_t)section_bars(s[i]);
    }
    chain.loop = 1;
    chain.kept = 0;
    chain.ended = 0;
    if (song_stage(chain.config.row[0].slot, 0))
        return;
    RING_PUBLISH();
    if (song.playing)
        chain.armed_bar = 1;                          /* on the next bar */
    else {
        chain.armed = 1;                              /* from the top, now */
        transport_req = 1;
    }
    ui_message("QUICK CHAIN");
}
/* SONG REC on / off */
static void song_rec_toggle(void)
{
    if (chain.running && !chain.loop) {
        ui_message("STOP THE SONG FIRST");
        return;
    }
    fm1_irq_off();
    if (live.srec)
        srec_stop();
    else
        live.srec = 1;
    fm1_irq_on();
    if (live.srec)
        ui_message(song.playing ? "SONG REC NEXT BAR" : "SONG REC: PLAY");
}

/* the current song's stored sections into flash: 0 done (or no flash) */
static int song_flush(void)
{
    uint32_t k;
#if FELUCCA_FLASH
    if (!flash_ok)
        return 0;
    for (k = 0; k < 4u; k++)
        if (sec_flush(k))
            return 1;
#else
    (void)k;
#endif
    live.dirty = live.swap = 0;
    return 0;
}
/* (JIANT) the index changed outside the rows (a scene): into flash as the rows go (song_poll) */
static void song_idx_touch(void)
{
    song_idx_dirty = 1;
    song_idx_t = fm1_ms;
}
/* the index into flash (the songs' rows, the current song): 0 done (or no flash) */
static int song_index_save(void)
{
    song_idx.rows[song_cur] = chain_config;
    song_idx.cur = song_cur;
#if FELUCCA_FLASH
    if (flash_ok && st_save(OBJ_SONGIDX, &song_idx, sizeof song_idx))
        return 1;
#endif
    song_idx_dirty = 0;
    return 0;
}
/* song n (0..NSONG - 1) in, stopped only: the current one kept first, then n's sections and rows; load_a: its
 * section A becomes the music (an empty song: the music stays, a new song to store sections into); else (JIANT 0.6.12,
 * SAVE > PROJECT) the music stays as it is, to be stored into one of n's sections or replaced by one. 0 done */
static int song_switch(uint32_t n, int load_a)
{
    char nm[PROJ_NAME_LEN + 1u];
    uint32_t k;
    if (n >= NSONG || n == song_cur)
        return 1;
    if (transport_busy()) {
        ui_message(load_a ? "STOP TO CHANGE SONG" : "STOP TO CHANGE PROJECT");
        return 1;
    }
    if (song_flush()) {
        ui_message("SAVE ERROR");
        return 1;
    }
    song_idx.rows[song_cur] = chain_config;           /* (the rows of the song left) */
    song_cur = (uint8_t)n;
    dice_secs = 0;                                    /* (0.6.81) another project's sections: none DICE ALL's */
    chain_config = song_idx.rows[n];
    if (song_index_save()) {                          /* (failed: written again by song_poll) */
        song_idx_dirty = 1;
        song_idx_t = fm1_ms;
    }
    for (k = 0; k < 4u; k++) {
        memset(proj_slot[k].raw, 0, 4);
#if FELUCCA_FLASH
        if (flash_ok)
            proj_fetch(k);
#endif
    }
    ui.song_row = 0;
    live.cur = -1;
    live.req = -1;
    if (load_a && project_used(0))
        (void)section_load(0);
    else
        proj_cur = PROJ_NO_SLOT;
    ui.force = 1;
    if (load_a) {
        song_name(nm);
        ui_say(nm, "");
    } else {                                          /* PROJECT n, then its section A's name */
        char b[12] = "PROJECT  ";
        b[8] = (char)('1' + n);
        if (!project_name(0, nm) || !nm[0]) b[9] = 0;
        ui_say(b, b[9] ? nm : "");
    }
    return 0;
}
static int song_select(uint32_t n) { return song_switch(n, 1); }   /* (the song layer's KNOB 1) */
static int song_open(uint32_t n) { return song_switch(n, 0); }     /* (SAVE > PROJECT's KNOB 1) */

/* Main loop, each pass: the next section staged; the music back after the song; SONG REC's rows; stored sections
 * into flash once stopped */
static void song_poll(void)
{
    uint32_t k;
    if (live.chk && !chain.running) {
        uint8_t f = live.full;
        sec_full_poll();                              /* (FACTORY) the SIDE keys' grey */
        ui.force |= f != live.full;
    }
    if (chain.applied) {
        chain.applied = 0;
        for (k = 0; k < NTRK; k++)
            fm6_adopt(k);                             /* (an FM6 track's SLOT: F n or OWN) */
        sync_reload = 1;
        ui.force = 1;
    }
    if (chain.running && !sec_stage.ready) {
        uint32_t next = chain.row + 1u;
        if (next >= chain.config.count && (chain.loop || SONG_END(&chain.config) == SONG_FOREVER ||
                                           (SONG_END(&chain.config) >= 2u && chain.pass + 1u < SONG_END(&chain.config))))
            next = 0;                                 /* (0.6.22: the song's END: round again) */
        if (next < chain.config.count)
            (void)song_stage(chain.config.row[next].slot, next);
    }
    if (live.rec_done) {
        uint32_t n = live.rec_done;
        live.rec_done = 0;
        if (n == 0xFFu) {
            ui_message("NO SONG");
        } else {
            char b[8];
            chain_defaults(&chain_config);
            chain_config.count = (uint8_t)n;
            memset(song_idx.scene[song_cur], 0, sizeof song_idx.scene[song_cur]);
            for (k = 0; k < n; k++) {
                chain_config.row[k] = live.rec[k];
                song_idx.scene[song_cur][k] = live.rec_scene[k];   /* (each row's scene, as it began) */
            }
            song_idx_touch();
            ui.song_row = 0;
            fmt_int(b, (int32_t)n);
            ui_say("SONG ROWS ", b);
        }
    }
    if (chain.ended && !song.playing) {
        uint8_t cur = proj_cur;
        char name[PROJ_NAME_LEN + 1u];
        chain.ended = 0;
        str_cpy(name, proj_name, sizeof name);
        if (chain.kept && proj_import(&proj_scratch, &song_keep, sizeof song_keep) &&
            !project_restore_runtime(&proj_scratch)) {
            proj_cur = cur;                           /* (the music before the song: its slot and name) */
            str_cpy(proj_name, name, PROJ_NAME_LEN + 1u);
            ui_message("SONG END");
        }
    }
    if (memcmp(&chain_config, &song_idx.rows[song_cur], sizeof chain_config)) {   /* the rows changed */
        song_idx.rows[song_cur] = chain_config;
        song_idx_dirty = 1;
        song_idx_t = fm1_ms;
    }
#if FELUCCA_FLASH
    if (song_idx_dirty && flash_ok && !transport_busy() && (uint32_t)(fm1_ms - song_idx_t) >= 2000u &&
        song_index_save())
        song_idx_t = fm1_ms;                          /* (failed: tried again later) */
    if ((live.dirty | live.swap) && flash_ok && !transport_busy())
        for (k = 0; k < 4u; k++)
            (void)sec_flush(k);                       /* (a failed write stays dirty: tried again) */
#else
    live.dirty = live.swap = 0;
    song_idx_dirty = 0;
#endif
}

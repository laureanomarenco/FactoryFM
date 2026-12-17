/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
/* Engine table (order = PRESETS browsing order and the engine numbers of the editor protocol), the
 * factory patterns (SEQ > PATTERNS) and the parts' sounds at power-on. */
#include "dsp.c"
#if FELUCCA_HOST_POWER
#include "smp_slots.c"          /* (ports/) the sample slots, the recorder, the LIVE buffers */
#endif
#include "eng_analog.c"
#include "eng_phase.c"
#include "eng_lofi.c"
#include "eng_formant.c"
#include "eng_wheel.c"
#include "eng_drum.c"           /* DRUM: the 8-lane DRUM-X kit (drumx_voice.c) */
#include "eng_noise.c"
#include "eng_fm6.c"            /* FM6: 6-operator FM, msfa ported (fm6_core.c, Apache-2.0) */
#include "eng_animal.c"         /* (JIANT 0.8.3) ANIMAL: animal calls (CMOS PULSE WHSTL WING GLOTT) */
#include "fm4_convert.c"        /* DIGITAL's tables, and its sounds -> FM6 */
#if FELUCCA_HOST_POWER
static void voice_kill(voice_t *v);   /* (voice.c) */
#include "eng_sample.c"         /* (ports/) SAMPLE: one shot, experimental modes, feedback, DESTROY, REC */
#include "eng_grain.c"          /* (ports/) GRAIN: granular, on a slot or LIVE */
#endif
#if FELUCCA_FM4
#include "eng_digital.c"        /* DIGITAL: four-operator FM (retired; FELUCCA_FM4=1 builds it) */
#endif

/* PHYS (engine 9): retired in TONIC (its 50 KB of voice state went to the song and the drums); SAMPLE (4), GRAIN (8) and
 * SLICE (13): retired in JIANT (core.h eng_gone). The numbers stay reserved, as DIGITAL's: the stores name engines by
 * index and the table is append-only. ENG_GONE below has no presets and is never offered (eng_ok); a sound of theirs
 * that arrives anyway -- a project, a user preset, the editor's PRESET / SET G_ENGSEL, a backup -- plays as ANALOG's
 * first preset (eng_live; project.c proj_phys_gone, ui.c set_engine_of, ui_input.c). A PHYS DRUM of before 1.0 and a
 * SAMPLE PERC still load as DRUM first (core.h drum_from_phys, drum_from_perc) */
static void phys_gone_note_on(struct track *t, voice_t *v) { (void)t; (void)v; }
static void phys_gone_render(struct track *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    (void)t; (void)v; (void)out; (void)n; (void)m;
}
static const engine_t ENG_GONE = {
    .name = "-",
    .page_title = {"-", "-"},
    .edit = {
        {"-", F_INT, 0, 127, 0, 0, 0}, {"-", F_INT, 0, 127, 0, 0, 0}, {"-", F_INT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 127, 0, 0, 0}, {"-", F_INT, 0, 127, 0, 0, 0}, {"-", F_INT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 127, 0, 0, 0}, {"-", F_INT, 0, 127, 0, 0, 0},
    },
    .note_on = phys_gone_note_on,
    .render = phys_gone_render,
    .knob = {P_E0, P_E1, P_E2, P_E3},
};
#define ENGI_PHYS_TO 0u          /* the engine a retired engine's sound plays as: ANALOG (its first preset) */

/* the editor protocol, user presets and projects store these indices: append, never reorder */
static const engine_t *const ENGINES[NENGINES] = {
    &ENG_ANALOG,                 /* 0 */
#if FELUCCA_FM4
    &ENG_DIGITAL,                /* 1 (ENGI_DIGITAL) */
#else
    &ENG_FM4_GONE,               /* 1: reserved (DIGITAL, retired: its sounds convert to FM6, fm4_convert.c) */
#endif
    &ENG_PHASE,                  /* 2 */
    &ENG_LOFI,                   /* 3 */
#if FELUCCA_HOST_POWER
    &ENG_SAMPLE,                 /* 4 (ENGI_SAMPLE; ports/ only: eng_sample.c) */
#else
    &ENG_GONE,                   /* 4: reserved (SAMPLE, retired in JIANT) */
#endif
    &ENG_FORMANT,                /* 5 VOICE (eng_formant.c: "voice" is a sounding note in voice.c) */
    &ENG_GONE,                   /* 6: reserved (TRIO, folded into ANALOG in JIANT 0.4: core.h analog_from_trio) */
    &ENG_WHEEL,                  /* 7 */
#if FELUCCA_HOST_POWER
    &ENG_GRAIN,                  /* 8 (ENGI_GRAIN; ports/ only: eng_grain.c) */
#else
    &ENG_GONE,                   /* 8: reserved (GRAIN, retired in JIANT) */
#endif
    &ENG_GONE,                   /* 9: reserved (PHYS, retired in TONIC: its sounds play as ANALOG) */
    &ENG_DRUM,                   /* 10 (ENGI_DRUM) */
    &ENG_NOISE,                  /* 11 */
    &ENG_FM6,                    /* 12 (ENGI_FM6) */
    &ENG_GONE,                   /* 13: reserved (SLICE, retired in JIANT) */
    &ENG_ANIMAL,                 /* 14 (ENGI_ANIMAL, JIANT 0.8.3) */
};

#if FELUCCA_HOST_POWER
/* (ports/) the engines of the big CPUs keep more values than EDIT's eight, in slots of other engines' a track of theirs
 * never reads (core.h: DRUM's lane levels P_LN0..7); stored in projects and user presets as those are. Their
 * descriptors (params.c track_desc) and a preset's values of them (ui.c apply_preset_to) */
static const param_desc_t *hp_xdesc(const track_t *t, uint32_t id)
{
    const engine_t *e = ENGINES[t->eng_req < NENGINES ? t->eng_req : 0u];
    if (e == &ENG_SAMPLE && id >= P_LN0 && id <= P_LN7)
        return smp_xdesc(t, id - P_LN0);
    if (e == &ENG_DRUM && (id == P_DXSMORPH || id == P_DXSBLEND || id == P_DXSSLOT || id == P_DXSMAP || id == P_DXSLEVEL))
        return dxs_desc(id);
    if (e == &ENG_GRAIN && ((id >= P_LN0 && id <= P_LN7) || id == P_GXQUANT || id == P_GXDAMP))
        return gr_xdesc(t, id);
    return 0;
}
static void hp_preset_x(track_t *t, const engine_t *e, uint32_t pi)
{
    uint32_t i;
    if (e == &ENG_SAMPLE)
        for (i = 0; i < 8u; i++)
            t->p[P_LN0 + i] = SMP_PRESET_X[pi % NELEM(SMP_PRESETS)][i];
    if (e == &ENG_DRUM) {                       /* (DRUM-X's sample layer: off, slot 1, SLOTS) */
        t->p[P_DXSSLOT] = 112;
        t->p[P_DXSMAP] = 125;
    }
    if (e == &ENG_GRAIN) {
        const uint8_t *x = GR_PRESET_X[pi % NELEM(GR_PRESETS)];
        for (i = 0; i < 8u; i++)
            t->p[P_LN0 + i] = x[i];
        t->p[P_GXQUANT] = x[8];
        t->p[P_GXDAMP] = x[9];
    }
}
#endif

/* a track's engine number as an index (the audio paths: a compare, cheaper than % NENGINES; a bad number: 0) */
static inline uint32_t eng_idx(uint32_t e) { return e < NENGINES ? e : 0u; }

/* the order the engines are shown in (PRESETS browsing and its ENG knob, the EDIT layer's keys, the editor's list):
 * engine indices, never DIGITAL's reserved 1 (with FELUCCA_FM4 it comes last). The indices stay as they are (the
 * stores and the protocol hold them); only this table orders them. (genres) DRUM-X, ANALOG, PHASE, FM6, LOFI, NOISE,
 * ANIMAL, VOICE, then WHEEL; was (0.9.9) DRUM-X VOICE ANIMAL LOFI ANALOG FM6 PHASE WHEEL NOISE. PROGRAM CHANGE numbers
 * the sounds in this order too (ui.c midi_pc_poll) */
static const uint8_t ENGINE_ORDER[NENG_SHOWN] = {
    ENGI_DRUM,                   /* DRUM (DRUM-X) */
    ENGI_ANALOG,                 /* ANALOG */
    ENGI_PHASE,                  /* PHASE */
    ENGI_FM6,                    /* FM6 */
    ENGI_LOFI,                   /* LOFI */
    ENGI_NOISE,                  /* NOISE */
    ENGI_ANIMAL,                 /* ANIMAL */
    ENGI_VOICE,                  /* VOICE */
    ENGI_WHEEL,                  /* WHEEL */
#if FELUCCA_HOST_POWER
    ENGI_SAMPLE, ENGI_GRAIN,     /* (ports/) SAMPLE GRAIN: after the FM-1's, so PROGRAM CHANGE numbers them as before */
#endif
#if FELUCCA_FM4
    ENGI_DIGITAL,                /* DIGITAL (retired, FELUCCA_FM4 builds only): after the rest */
#endif
};

/* the engines one can pick (engine 1 only with FELUCCA_FM4), in ENGINE_ORDER: eng_ok(e), the n-th of them
 * eng_vis(n), e's place among them eng_rank(e), the next / previous one eng_step(e, dir) (wraps) */
static int eng_ok(uint32_t e) { return e < NENGINES && (FELUCCA_FM4 || e != ENGI_DIGITAL) && !eng_gone(e); }
/* the engine a stored engine number plays on: DIGITAL (without FELUCCA_FM4) FM6, a retired one ANALOG, a bad number ANALOG */
static uint32_t eng_live(uint32_t e)
{
    return e >= NENGINES ? 0u : eng_gone(e) ? ENGI_PHYS_TO : !eng_ok(e) ? ENGI_FM6 : e;
}
static uint32_t eng_vis(uint32_t n) { return ENGINE_ORDER[n % NENG_SHOWN]; }
static uint32_t eng_rank(uint32_t e)
{
    uint32_t n;
    e = eng_live(e);                             /* (DIGITAL: FM6, PHYS: ANALOG) */
    for (n = 0; n < NENG_SHOWN && ENGINE_ORDER[n] != e; n++)
        ;
    return n < NENG_SHOWN ? n : 0u;
}
static uint32_t eng_step(uint32_t e, int32_t dir)
{
    return eng_vis((eng_rank(e % NENGINES) + (dir > 0 ? 1u : NENG_SHOWN - 1u)) % NENG_SHOWN);
}

/* factory sequence patterns: SEQ > PATTERNS loads one into the selected track (ui.c pat_load); a preset
 * only suggests one with PAT(n), loading a sound never touches the steps. Absolute notes, loaded as they
 * are (DRUM plays them as GM drums, SLICE as slices; SCL TRANS and OCT transpose): 0 = rest;
 * flags 1 = accent, 2 = slide, 4 = tie (holds the previous note). Names: at most 8 characters */
#define T_ 4
static const struct {
    const char *name;
    uint8_t note[16], flags[16];
} PATTERNS[] = {
    {"ACID", {45, 45, 57, 45, 0, 48, 45, 55, 45, 0, 57, 52, 45, 48, 0, 50},          /* 1 */
     {1, 0, 2, 0, 0, 0, 1, 2, 0, 0, 1, 0, 0, 2, 0, 1}},
    {"OFFBEAT", {0, 36, 0, 36, 0, 36, 0, 48, 0, 36, 0, 36, 0, 39, 0, 43},          /* 2 bass */
     {0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0}},
    {"MELODY", {60, 0, 67, 0, 72, 67, 0, 64, 62, 0, 69, 0, 74, 69, 0, 67},         /* 3 pluck */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    {"LEAD", {72, 0, 0, 74, 0, 0, 76, 0, 79, 0, 76, 0, 74, 0, 0, 0},               /* 4 */
     {1, T_, 0, 2, T_, 0, 0, 0, 1, 0, 2, 0, 0, T_, T_, 0}},
    {"PAD", {60, 0, 0, 0, 0, 0, 0, 0, 57, 0, 0, 0, 55, 0, 0, 0},                   /* 5 long notes */
     {0, T_, T_, T_, T_, T_, T_, 0, 0, T_, T_, 0, 0, T_, T_, 0}},
    {"KEYS", {0, 0, 60, 0, 0, 63, 0, 0, 0, 0, 60, 0, 0, 65, 0, 63},                /* 6 offbeat stabs */
     {0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}},
    {"BELL", {72, 0, 0, 79, 0, 0, 84, 0, 0, 0, 76, 0, 0, 0, 0, 0},                 /* 7 sparse */
     {1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"SUB", {36, 0, 0, 0, 0, 0, 0, 36, 0, 0, 34, 0, 0, 0, 0, 0},                   /* 8 low, held */
     {1, T_, T_, T_, 0, 0, 0, 0, 0, 0, 0, T_, T_, T_, 0, 0}},
    /* SLICE (eng_slice.c): note = C4 + slice */
    {"CHOP", {60, 61, 62, 67, 64, 65, 60, 69, 68, 70, 62, 67, 72, 72, 74, 64},     /* 9 16 slices re-ordered */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"STUTTER", {60, 60, 61, 61, 62, 0, 63, 63, 64, 65, 65, 0, 66, 66, 66, 67},    /* 10 8 slices, repeats */
     {1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0}},
    {"SLICES", {60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75},   /* 11 in order */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* DRUM (General MIDI: 36 kick, 38 snare, 42 closed / 46 open hi-hat) */
    {"BEAT", {36, 42, 42, 42, 38, 42, 36, 42, 36, 42, 42, 36, 38, 42, 46, 42},     /* 12 */
     {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}},
    /* 16ths up a C minor arpeggio, twice: the line the ARP presets (RAVE, ARP 8BIT, ARP LEAD) suggest
     * now that the arpeggiator is the track's and a preset no longer switches it on */
    {"ARP", {48, 51, 55, 60, 63, 67, 72, 75, 48, 51, 55, 60, 63, 67, 72, 75},       /* 13 */
     {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0}},
};
#undef T_
#define NPATTERNS (sizeof PATTERNS / sizeof PATTERNS[0])

/* (genres) the parts at power-on, INIT SYSTEM and NEW PROJECT (engine, preset, PATTERNS[n - 1] in the sequencer,
 * 0 = empty: all are): T1 DRUM-X POST PUNK, T2 ANALOG HOOK BASS, T3 ANALOG PUNK LEAD, T4 ANALOG FACTORY PAD, T5 PHASE
 * DARK GLASS, T6 NOISE IND CLANG (a struck-metal hit). Each its preset's sound, dry (ui.c power_sound_of: no DIST CHOR DLY REV send, the
 * effects are the player's to add). The DRUM-X kit is the section's: the start kit is POST PUNK (drumx_voice.c DX_KIT_INIT), its
 * snare sent into the reverb (DX_SND_INIT); T1 is the only DRUM track, so kits can be browsed from it.
 * The numbers are the places in the preset lists: the genre presets come first in DRUM, ANALOG and PHASE (the
 * factory ones follow, after DRUM_NGEN 4, ANALOG_NGEN 16, PHASE_NGEN 4, NOISE_NGEN 1 of them) */
#define DRUM_NGEN 4u
#define ANALOG_NGEN 16u
#define ANALOG_GTR 41u           /* (YELL 1.6.0) the six guitars: last in ANALOG's list (no stored number moves) */
#define PHASE_NGEN 4u
#define NOISE_NGEN 1u
#define DRUM_DEF_KIT 2u          /* POST PUNK (eng_drum.c / drumx_voice.c): the start kit, DX_KIT_DEF */
/* (YELL) the factory DRUM-X kit, what an older project's drums were (a project of before the genre kits, or of a
 * format with no kit of its own: project.c's migrations; 1.4.0: GEN, which built its kits from it, removed): DRUM's
 * preset DRUM_NGEN, DX_KITS' too. Never the start kit: an old project sounds as it did */
#define DRUM_OLD_KIT DRUM_NGEN
#define DX_KIT_OLD (DX_KITS[DRUM_OLD_KIT].lane)
#define DX_LAY_OLD (DX_KITS[DRUM_OLD_KIT].lay)
#define TRK_PR_POST_PUNK 2u      /* DRUM */
#define TRK_PR_IND_CLANG 0u      /* NOISE */
#define TRK_PR_HOOK_BASS 9u      /* ANALOG */
#define TRK_PR_PUNK_LEAD 6u      /* ANALOG */
#define TRK_PR_FACTORY_PAD 15u   /* ANALOG */
#define TRK_PR_DARK_GLASS 3u     /* PHASE */
static const uint8_t TRK_DEF[NPART][3] = {{ENGI_DRUM, TRK_PR_POST_PUNK, 0}, {ENGI_ANALOG, TRK_PR_HOOK_BASS, 0},
                                          {ENGI_ANALOG, TRK_PR_PUNK_LEAD, 0}, {ENGI_ANALOG, TRK_PR_FACTORY_PAD, 0},
                                          {ENGI_PHASE, TRK_PR_DARK_GLASS, 0}, {ENGI_NOISE, TRK_PR_IND_CLANG, 0}};
/* the parts at power-on through 0.9.8 (the same columns): what an old project's tracks it had no room for load as
 * (project.c proj_new_tracks, PROJ_DEF_SOUND: format 1's tracks 2..4, a 4-track format's T5 / T6): never change what they
 * sound as. ANALOG ACID, FM6 PAD (was DIGITAL PAD), LOFI PULSE LD (3: BYTE first), DRUM KIT; (JIANT 0.6) PHASE's
 * first, WHEEL's first. (genres) the numbers of ANALOG, DRUM and PHASE are shifted past the genre presets: they are the
 * same sounds as before */
static const uint8_t TRK_OLD[NPART][3] = {{0, 4 + ANALOG_NGEN, 0}, {ENGI_FM6, 4, 0}, {3, 3, 0},
                                          {ENGI_DRUM, 0 + DRUM_NGEN, 0}, {2, 0 + PHASE_NGEN, 0}, {7, 0, 0}};
static uint32_t trk_old_engine(uint32_t i) { return TRK_OLD[i % NPART][0]; }
static uint32_t trk_def_engine(uint32_t i) { return TRK_DEF[i % NPART][0]; }

/* (YELL) each factory preset's starting LEVEL (0..127, about 0.5 dB a step; 104 is LEVEL's default), in its
 * list's order: what brings it to one loudness with the others, as a part alone, before the master (tests/level_test.c
 * measures it: K-weighted, LUFS). The targets come from the owner's own mixes (assets/ref's backup of 2026-12-15,
 * where the start sounds were turned down 10..25 dB against the drums): bass and pad -29, lead -34, the rest -32, the
 * kits -23.6 (POST PUNK at 104). Raised at most to 112 (+4 dB; ANIMAL's DOVE, which the measure does not play
 * right, kept at 104). ui.c: the power-on parts start at theirs, and moving a part from one factory sound to another
 * moves its LEVEL by the difference (preset_level). A preset added, moved or removed: its value here too (the count
 * is checked below, the order is not) */
static const uint8_t ANALOG_LVL[] = {
     88, 112,  69, 101,  76,  80,   /* POP BASS, MORODER, POP LEAD, POP STAB, PUNK BASS, SYNC BUZZ */
     58, 101,  83,  90,  66,  65,   /* PUNK LEAD, PUNK STAB, POST BASS, HOOK BASS, COLD PAD, ICE LEAD */
     91,  77,  56,  67,  64,  62,   /* EBM BASS, IND GRIND, IND SIREN, FACTORY PAD, SAW LEAD, SOFT PAD */
     86,  63,  94,  75,  64,  75,   /* SQR BASS, PWM STR, ACID, SINE KEY, RAVE, SUB BASS */
     80,  73,  59,  60,  63,  72,   /* PLUCK, BRASS, WIND, STRINGS, SYNC LEAD, RING BELL */
     91,  65,  88,  63,  92,  68,   /* FAT BASS, JUNO PAD, REESE, HOOVER, DUB STAB, CELLO */
     91,  64,  63,  70,  69,        /* ARP PLUCK, MOOG LEAD, DARK PAD, GLASS KEYS, ORGAN SQR */
     64,  64,  77,  71,  63,  61,   /* (YELL 1.6.0) PUNK GTR, POST GTR, SCRATCH GTR, IND GTR, FUZZ GTR, LEAD GTR */
};
static const uint8_t PHASE_LVL[] = {
     81,  80,  64,  59,  57,  55,   /* COLD BASS, EBM BUZZ, NEW WAVE, DARK GLASS, BRASS, ORGAN */
     56,  82,  71,  68,  73,  81,   /* STRING, RESO, BELL, WIRE, GROWL, FB BASS */
     65,  59,  81,  83,  59,  64,   /* CZ PIANO, GLASS PAD, DIGI STAB, SYN BASS, VOX PAD, HARP */
     62,  70,                       /* PD LEAD, RING KEYS */
};
static const uint8_t LOFI_LVL[] = {
     86,  85,  98,  75,  95,  78,   /* BYTEBEAT, BYTE VAR, BYTE BENT, PULSE LD, WAVE BASS, 8BIT KEYS */
     81,  70,  88,  85,  95,  80,   /* WAVE LEAD, STEP LEAD, BYTE TONE, FLOAT FM, FLOAT ARP, FLOAT PAD */
     69, 105,  90,  77,  82,        /* CHIP PAD, GB ARP, TRI BASS, SOFT CHIP, SAW CHIP */
};
static const uint8_t FORMANT_LVL[] = {
     76,  61,  82,  66,  62,  51,   /* CHOIR AAH, VOX LEAD, WOW BASS, WHISPER, OOH PAD, CHANT */
     73,  63,  66,  63,  64,  61,   /* TALK BOX, CANTOR ES, CANTORA ES, SINGER EN, UTA JA, WORD CHOIR */
     65,  70,  76,                  /* SCAT EN, ROBOT EN, WHISPER JA */
};
static const uint8_t WHEEL_LVL[] = {
     73,  74,  70,  75,  67,  70,   /* FULL ORGAN, JAZZ PERC, GOSPEL, SOFT FLUTE, ROCK DRIVE, DUB ORGAN */
     70,  80,  68,  82,             /* SOFT KEYS, CHURCH, WAVE ORGAN, REED BASS */
};
static const uint8_t DRUM_LVL[] = {
    101, 108, 104, 103, 103, 100,   /* SYNTH POP, ELECTROPUNK, POST PUNK, EBM FACTORY, DRUM-X, 909 CLUB */
    100, 112, 102, 105, 103, 104,   /* 808 BOOM, LOFI DUST, INDUSTRIAL, ACOUSTIC, DUB ROOTS, TECHNO RAW */
    105,                            /* BREAKS */
};
static const uint8_t NOISE_LVL[] = {
    103, 108,  82,  80,  88, 112,   /* IND CLANG, WIND, RAIN, ARCADE, METAL, SEA */
     75, 110,  99,                  /* HISS PAD, CRACKLE, TAPE AIR */
};
static const uint8_t FM6_LVL[] = {
     69,  70,  88,  72,  82,  89,   /* TINE EP, BELL, FM BASS, BRASS, PAD, MARIMBA */
     86,  84,  74,  70,  84,  75,   /* ORGAN, PLUCK, ICE BELL, DX KEYS, FM PLUCK, SOFT BELL */
     82,  90,  89,                  /* FM STRINGS, HARD BASS, WOOD */
};
static const uint8_t ANIMAL_LVL[] = {
     76,  75,  69,  80,  78,  75,   /* CMOS BIRD, CMOS TRILL, CMOS MONKEY, CMOS BUG, CRICKET, TREE CRICKT */
     95,  77,  76,  77,  86,  72,   /* KATYDID, CICADA, TREEFROG, TOAD, BULLFROG, CANARY */
     68, 104,  83,  67,  82,  97,   /* CARDINAL, DOVE, OWL, PEEPER, BAT, MOSQUITO */
    100,  98,  81,  87,  86,  84,   /* BEE, FLY, WOLF, DOG BARK, ROAR, PURR */
};
_Static_assert(sizeof ANALOG_LVL == sizeof ANALOG_PRESETS / sizeof ANALOG_PRESETS[0], "ANALOG_LVL: one LEVEL per preset");
_Static_assert(sizeof PHASE_LVL == sizeof PHASE_PRESETS / sizeof PHASE_PRESETS[0], "PHASE_LVL: one LEVEL per preset");
_Static_assert(sizeof LOFI_LVL == sizeof LOFI_PRESETS / sizeof LOFI_PRESETS[0], "LOFI_LVL: one LEVEL per preset");
_Static_assert(sizeof FORMANT_LVL == sizeof FORMANT_PRESETS / sizeof FORMANT_PRESETS[0], "FORMANT_LVL: one LEVEL per preset");
_Static_assert(sizeof WHEEL_LVL == sizeof WHEEL_PRESETS / sizeof WHEEL_PRESETS[0], "WHEEL_LVL: one LEVEL per preset");
_Static_assert(sizeof DRUM_LVL == sizeof DRUM_PRESETS / sizeof DRUM_PRESETS[0], "DRUM_LVL: one LEVEL per preset");
_Static_assert(sizeof NOISE_LVL == sizeof NOISE_PRESETS / sizeof NOISE_PRESETS[0], "NOISE_LVL: one LEVEL per preset");
_Static_assert(sizeof FM6_LVL == sizeof FM6_PRESETS / sizeof FM6_PRESETS[0], "FM6_LVL: one LEVEL per preset");
_Static_assert(sizeof ANIMAL_LVL == sizeof ANIMAL_PRESETS / sizeof ANIMAL_PRESETS[0], "ANIMAL_LVL: one LEVEL per preset");
static const struct { const engine_t *e; const uint8_t *lvl; } PRESET_LVL[] = {
    {&ENG_ANALOG, ANALOG_LVL}, {&ENG_PHASE, PHASE_LVL}, {&ENG_LOFI, LOFI_LVL}, {&ENG_FORMANT, FORMANT_LVL}, {&ENG_WHEEL, WHEEL_LVL}, {&ENG_DRUM, DRUM_LVL}, {&ENG_NOISE, NOISE_LVL}, {&ENG_FM6, FM6_LVL}, {&ENG_ANIMAL, ANIMAL_LVL}};
/* (YELL 1.6.0) what a preset_t cannot say (its DIST is a send amount only): DIST's TYPE and TONE, the HP+LP's
 * high-pass, the compressor (COMP 0..127, stored inverted in P_COMP: 127 = off). For the guitars; every other preset
 * leaves them at their defaults, as before (ui.c apply_preset_to: preset_xfx) */
static const struct { const engine_t *e; uint8_t pi, dtype; int8_t dtone; uint8_t hcut, comp; } PRESET_XFX[] = {
    {&ENG_ANALOG, ANALOG_GTR, 5u, 15, 24, 30},     /* PUNK GTR: AMP; HP ~100 Hz */
    {&ENG_ANALOG, ANALOG_GTR + 1u, 5u, 20, 40, 40},    /* POST GTR: AMP brighter; HP ~220 Hz, thin */
    {&ENG_ANALOG, ANALOG_GTR + 2u, 1u, 30, 48, 30},    /* SCRATCH GTR: HARD, bright; HP ~320 Hz */
    {&ENG_ANALOG, ANALOG_GTR + 3u, 5u, -10, 28, 60},   /* IND GTR: AMP darker; HP ~120 Hz, tight; squeezed */
    {&ENG_ANALOG, ANALOG_GTR + 4u, 1u, 25, 16, 0},     /* FUZZ GTR: HARD; HP ~65 Hz */
    {&ENG_ANALOG, ANALOG_GTR + 5u, 5u, 15, 32, 50},     /* LEAD GTR: AMP; HP ~150 Hz; sustain */
};
static void preset_xfx(track_t *t, const engine_t *e, uint32_t pi)
{
    uint32_t i;
    for (i = 0; i < NELEM(PRESET_XFX); i++)
        if (PRESET_XFX[i].e == e && PRESET_XFX[i].pi == pi) {
            t->p[P_DTYPE] = PRESET_XFX[i].dtype;
            t->p[P_DTONE] = PRESET_XFX[i].dtone;
            t->p[P_HCUT] = PRESET_XFX[i].hcut;
            t->p[P_COMP] = (int16_t)(127 - PRESET_XFX[i].comp);
        }
}
_Static_assert(ANALOG_GTR + 6u == NELEM(ANALOG_PRESETS), "the guitars: ANALOG's last six");
#define PRESET_LVL_DEF 104u      /* params.c: LEVEL's default (an engine without a table: ports/, DIGITAL) */
static uint32_t preset_level(uint32_t e, uint32_t pi)
{
    const engine_t *en = ENGINES[e % NENGINES];
    uint32_t k;
    for (k = 0; k < sizeof PRESET_LVL / sizeof PRESET_LVL[0]; k++)
        if (PRESET_LVL[k].e == en)
            return pi < en->npresets ? PRESET_LVL[k].lvl[pi] : PRESET_LVL_DEF;
    return PRESET_LVL_DEF;
}

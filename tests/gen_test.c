/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * JIANT (0.6.91) the song generator (firmware/src/gen.c) measured, on the host build of the UI tests.
 * (FACTORY) GEN, its screen and the whole piece it made are removed: what is left is the core SEQ + SELECT dices a
 * track's sequence with (gen.c dice_seq). Measured here on the power-on project: each track diced 20 times, every note
 * in the track's scale, the same sequence twice running rarely, the DRUM track's hits on the lanes (no step RATCH on a
 * kit); EDIT + SELECT never the same preset twice running; HOME + SELECT opens nothing, HOME has no GEN pages.
 *   cc -O1 -w -Ibuild/gen -Ifirmware/src -Itests -o build/host/gen_test tests/gen_test.c -lm */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

static int gcheck(const char *what, int ok)
{
    printf("gen: %-74s %s\n", what, ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}
static int in_scale(const track_t *t, int32_t n)
{
    uint32_t mask = scale_mask(t);
    return (mask >> (uint32_t)((n - t->p[P_ROOT] + 120) % 12)) & 1u;
}
int main(void)
{
    int bad = 0;
    uint32_t k, i, pr;
    {   /* SEQ + SELECT x 20 on every track of the power-on project */
        uint32_t out = 0, all = 0, same = 0, hits = 0, stepr = 0, drums = 0, msg_bad = 0;
        ui_power_on();
        ui_rec_prefs |= PREF_SIX >> 8; rp_apply();      /* TRACKS 6 */
        for (k = 0; k < NTRK; k++) {
            track_t *t = &trk[k];
            uint32_t last = 0;
            for (pr = 0; pr < 20u; pr++) {
                uint32_t sg;
                const char *m;
                host_ticks += 990000u;
                m = dice_seq(t);
                msg_bad += !m || strncmp(m, "SEQ DICED: ", 11) != 0;
                sg = steps_sig(t);
                same += pr && sg == last;
                last = sg;
                for (i = 0; i < dlen(t); i++) {
                    const step_t *s = &t->step[i];
                    if (s->time != ST_NOTE) continue;
                    if (drum_track(t)) {
                        hits += s->hit != 0;
                        stepr += step_ratchet(s) > 1u;
                    } else
                        for (uint32_t j = 0; j < s->n; j++) { all++; out += !in_scale(t, s->note[j]); }
                }
            }
            drums += drum_track(t);
        }
        printf("gen: SEQ + SELECT x 20 a track: %u notes, %u out of the scale; drum hits %u; the same twice running %u\n",
               all, out, hits, same);
        bad += gcheck("SEQ + SELECT: every track a sequence, its message, the same twice running under 5 %", all > 0u &&
                      same * 20u < 20u * NTRK && !msg_bad);   /* (dice_seq tries 4 streams: without a piece of GEN's behind
                                                               * it a lead may come back, 2 in 120 before GEN went too) */
        bad += gcheck("  the notes in the track's scale (the approaches: under 4 %)", out * 25u < all);
        bad += gcheck("  the DRUM track: hits on its lanes, no step RATCH on a kit", drums == 1u && hits > 0u && !stepr);
    }
    {   /* EDIT + SELECT x 30, on FM6 (15 presets) */
        uint32_t last = 0xFFFF, rep = 0;
        ui_power_on();
        set_engine_of(&trk[1], ENGI_FM6);
        for (pr = 0; pr < 30u; pr++) { host_ticks += 700000u; sound_dice_of(&trk[1], 1); rep += trk[1].preset == last; last = trk[1].preset; }
        bad += gcheck("EDIT + SELECT: never the same preset twice running (FM6 x 30)", !rep);
    }
    {   /* (FACTORY) no GEN: HOME's pages ECO MACROS BEING ROUTES; HOME + SELECT opens nothing */
        uint32_t n = 0;
        uint8_t v[16];
        ui_power_on();
        n = nav_list(SEC_HOME, v);
        held_turn(B_HOME, 1); frames(400);
        bad += gcheck("(FACTORY) HOME: four pages, no GEN; HOME + SELECT opens nothing", n == 4u && !ui.confirm);
    }
    printf(bad ? "gen: %d FAILED\n" : "gen: all passed\n", bad);
    return bad ? 1 : 0;
}

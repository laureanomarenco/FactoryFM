/* SPDX-License-Identifier: GPL-3.0-only
 * (FACTORY) */
/* The tracks' SIDES (EDIT held, A3): each track has two takes of its sequence, its steps, its LEN and DIV and
 * its automation; the sound, the mix and everything else are the track's, the same on both. The take that plays is the
 * track's own (track_t step[], motion); the other one waits here, packed. They are the section's: saved, loaded,
 * undone and restored at power-on with it (project.c: FUNC's block 'T' 'S', the last).
 *
 * trk_alt_t (core.h): on: bit t = track t plays its SIDE B; has: bit t = its other take is kept in b[0 .. len - 1], the
 * records one after another:
 *   track, LEN, DIV, motion on (0 / 1), motion records n, a 64-bit map of the steps that are not empty, those steps
 *   alone, the n motion records (4 bytes each, motion_event_t).
 * A step: a plain note is 3 bytes, its note (0..127), velocity, flags. Any other: 3 bytes, bit 7 of the first set, the
 * other 20 bits (the first byte's 6..0 from bit 0, then the two others) the step_t bytes that are not 0, then those.
 * Included by project.c (the host tests of the formats too): only core.h and what project.c has. */
_Static_assert(sizeof(step_t) == 20u, "a stored take's step: its 20 bytes");
#define TA_HEAD 13u                              /* a record before its steps */

static int ta_step_empty(const step_t *s)
{
    uint32_t i;
    const uint8_t *b = (const uint8_t *)s;
    for (i = 4; i < sizeof *s; i++)              /* (the notes of a step with none do not count) */
        if (b[i] != (i == __builtin_offsetof(step_t, time) ? ST_REST : 0u))
            return 0;
    return 1;
}
static uint32_t ta_step_put(uint8_t *o, const step_t *s)   /* at most 23 bytes; how many */
{
    const uint8_t *b = (const uint8_t *)s;
    uint32_t i, m = 0, n = 3;
    for (i = 0; i < sizeof *s; i++)
        if (b[i])
            m |= 1u << i;
    if (s->n == 1u && s->time == ST_NOTE && s->note[0] < 128u && !(m & ~0xD1u)) {   /* (note[0], n, flags, vel) */
        o[0] = s->note[0]; o[1] = s->vel; o[2] = s->flags;
        return 3;
    }
    o[0] = (uint8_t)(0x80u | (m & 127u)); o[1] = (uint8_t)(m >> 7); o[2] = (uint8_t)(m >> 15);
    for (i = 0; i < sizeof *s; i++)
        if (b[i])
            o[n++] = b[i];
    return n;
}
/* the step at b (end: past the last byte) -> *s: its bytes, 0 = not one */
static uint32_t ta_step_get(step_t *s, const uint8_t *b, const uint8_t *end)
{
    uint8_t *d = (uint8_t *)s;
    uint32_t i, m, n = 3;
    memset(s, 0, sizeof *s);
    if (end - b < 3)
        return 0;
    if (b[0] < 128u) {
        s->note[0] = b[0]; s->n = 1; s->time = ST_NOTE; s->vel = b[1]; s->flags = b[2];
    } else {
        m = (b[0] & 127u) | (uint32_t)b[1] << 7 | (uint32_t)b[2] << 15;
        if (m >> sizeof *s)
            return 0;
        for (i = 0; i < sizeof *s; i++)
            if ((m >> i) & 1u) {
                if (b + n >= end)
                    return 0;
                d[i] = b[n++];
            }
    }
    for (i = 0; i < 4u; i++)
        if (s->note[i] > 127u)
            return 0;
    if (s->n > 4u || s->time > ST_REST || (s->flags & ~(3u | SF_RATCH | SF_MFINE)) || s->vel > 127u || (s->acc & ~s->hit) ||
        s->probability > 101u || s->comp >= CP_N || s->comp2 >= CP_N || CT_DIV(s) >= CT_NDIV || s->ctime > 127u)
        return 0;
    return n;
}
/* the record at pos of a -> st (NSTEP steps) and m (0: only checked); where the next one begins, 0 = damaged */
static uint32_t ta_get(const trk_alt_t *a, uint32_t pos, step_t *st, motion_store_t *m)
{
    const uint8_t *b = a->b + pos, *end = a->b + a->len, *q = b + TA_HEAD;
    step_t tmp;
    uint32_t i, n;
    if (a->len > TRK_ALT_MAX || pos + TA_HEAD > a->len || b[0] >= NTRK || b[1] < 1u || b[1] > NSTEP || b[3] > 1u ||
        b[4] > MOTION_MAX || (int32_t)b[2] < TP[P_SDIV].min || (int32_t)b[2] > TP[P_SDIV].max)
        return 0;
    for (i = 0; i < NSTEP; i++) {
        step_t *s = st ? &st[i] : &tmp;
        if (!((b[5u + i / 8u] >> (i & 7u)) & 1u)) {
            memset(s, 0, sizeof *s);
            s->time = ST_REST;
            continue;
        }
        if (!(n = ta_step_get(s, q, end)))
            return 0;
        q += n;
    }
    n = b[4] * sizeof(motion_event_t);
    if ((uint32_t)(end - q) < n)
        return 0;
    for (i = 0; i < b[4]; i++) {
        motion_event_t e;
        memcpy(&e, q + i * sizeof e, sizeof e);
        if (MOTION_TRK(&e) != b[0] || MOTION_ID(&e) >= MOT_DJF + 1u)
            return 0;
    }
    if (m) {
        memset(m, 0, sizeof *m);
        m->count = b[4];
        m->on = (uint8_t)(b[3] << b[0]);
        memcpy(m->event, q, n);
        if (!motion_valid(m))
            return 0;
    }
    return (uint32_t)(q - a->b) + n;
}
static int32_t ta_find(const trk_alt_t *a, uint32_t k)  /* track k's record, -1 none */
{
    uint32_t pos = 0, nx;
    while (pos < a->len && (nx = ta_get(a, pos, 0, 0)) != 0u) {
        if (a->b[pos] == k)
            return (int32_t)pos;
        pos = nx;
    }
    return -1;
}
static int ta_ok(const trk_alt_t *a)                    /* whole: every record good, one a track, as has says */
{
    uint32_t pos = 0, seen = 0, nx;
    if (a->len > TRK_ALT_MAX || ((a->on | a->has) >> NTRK))
        return 0;
    while (pos < a->len) {
        if (!(nx = ta_get(a, pos, 0, 0)) || ((seen >> a->b[pos]) & 1u))
            return 0;
        seen |= 1u << a->b[pos];
        pos = nx;
    }
    return seen == a->has;
}
/* a without track k's record */
static void ta_drop(trk_alt_t *a, uint32_t k)
{
    int32_t p = ta_find(a, k);
    if (p >= 0) {
        uint32_t nx = ta_get(a, (uint32_t)p, 0, 0), i;
        for (i = nx; i < a->len; i++)
            a->b[(uint32_t)p + i - nx] = a->b[i];
        a->len = (uint16_t)(a->len - (nx - (uint32_t)p));
    }
    a->has &= (uint8_t)~(1u << k);
}
/* a with a record of track k more (it has none): its steps, LEN, DIV and the events of m that are its; 0 = no room */
static int ta_add(trk_alt_t *a, uint32_t k, const step_t *st, uint32_t len, uint32_t div, const motion_store_t *m)
{
    uint8_t *b = a->b + a->len, s[24];
    uint32_t i, n = a->len + TA_HEAD, c;
    if (n > TRK_ALT_MAX)
        return 0;
    memset(b, 0, TA_HEAD);
    b[0] = (uint8_t)k; b[1] = (uint8_t)len; b[2] = (uint8_t)div; b[3] = (uint8_t)((m->on >> k) & 1u);
    for (i = 0; i < NSTEP; i++) {
        if (ta_step_empty(&st[i]))
            continue;
        c = ta_step_put(s, &st[i]);
        if (n + c > TRK_ALT_MAX)
            return 0;
        memcpy(a->b + n, s, c);
        n += c;
        b[5u + i / 8u] |= (uint8_t)(1u << (i & 7u));
    }
    for (i = 0; i < m->count; i++)
        if (MOTION_TRK(&m->event[i]) == k) {
            if (n + sizeof m->event[0] > TRK_ALT_MAX)
                return 0;
            memcpy(a->b + n, &m->event[i], sizeof m->event[0]);
            n += sizeof m->event[0];
            b[4]++;
        }
    a->len = (uint16_t)n;
    a->has |= (uint8_t)(1u << k);
    return 1;
}

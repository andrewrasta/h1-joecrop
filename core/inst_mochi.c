/* h1 - MOCHI: the two electric pianos, as machines and not as recordings, and a grand.
 *
 * A Rhodes is a steel tine swinging in front of a magnet, a Wurlitzer a steel reed swinging through a charged plate.
 * What either does is nearly a plain sine; the sound is made where it is picked up, because the pickup hears the
 * middle of the swing far more than the ends. Swing a little and it is a flute; swing past the pickup and it barks.
 * So the bark is not a filter: it comes from how hard the key was struck, and goes as the swing dies.
 *
 *   u = offset + swing sin(wt)            where the tine is, in pickup widths
 *   Rhodes:      d/dt of (1 + u^2)^-1/2   a coil hears the change of the field
 *   Wurlitzer:   (1 + u^2)^-3/2           a plate hears the field itself
 *
 * Fitted to recordings of a 1977 Rhodes Mark I (jRhodes3d, Jeffrey Learman, CC BY 4.0) and a Wurlitzer EP200 (Greg
 * Sullivan, CC BY 3.0): the overtones of 66 and 35 notes came out within 1.4 and 3 dB of them. The swings, the
 * offsets and the speeds they die at below are from those; no recording is in here.
 *
 *   K1 BARK    how far the hammer throws it: flute .. growl
 *   K2 BELL    the tine's own ting, 7.3 times the note, and the hammer's tick
 *   K3 MOTION  the box it is played through: tremolo, chorus, phaser or wah
 *   K4 DRIVE   the amplifier: clean .. torn
 *   ENV SUSTAIN   the pedal: how long a note rings once let go, and how much the other strings sing with it (halo)
 *
 * Its picture is the cat in cat.c; with -DH1_HAMSTER as well, the hamster in hamster.c. */
#include "internal.h"
#include "dsp.h"
#include "str.h"
#include "mochi_data.h"

#ifdef H1_HAMSTER
void hamster_draw(const Vis *vis);               /* hamster.c */
#define PICTURE hamster_draw
#else
void cat_draw(const Vis *vis);                   /* cat.c */
#define PICTURE cat_draw
#endif

enum { MV_TREM, MV_PAN, MV_CHORUS, MV_PHASE, MV_WAH };
typedef struct Kind {
    uint8_t reed, move;
    f32 off;                     /* where it hangs before the pickup */
    f32 swing, bell;             /* over what was measured, and over the knob */
    f32 rate, depth;             /* the box: turns a second, and how far at MOTION's middle */
    f32 drive;                   /* the amplifier, before the knob */
    f32 lo, hi;                  /* the band the speaker has, Hz */
    f32 air;                     /* the top lifted (+) or not, from 1.8 kHz */
} Kind;
static const Kind KIND[NALGO] = {
    /*  reed move       off    swing  bell  rate   depth  drive  lo      hi        air */
    {0, MV_TREM,   0.95f, 1.00f, 1.0f, 4.60f, 0.00f, 0.30f,  35.0f, 11000.0f, 0.3f},      /* STAGE: straight out of the harp */
    {0, MV_PAN,    0.90f, 0.85f, 0.8f, 5.20f, 0.60f, 0.55f,  45.0f,  5500.0f, 0.1f},      /* SUITCASE: across its two speakers */
    {0, MV_CHORUS, 0.60f, 0.75f, 3.2f, 0.62f, 0.60f, 0.15f,  90.0f, 15000.0f, 1.5f},      /* DYNO: the tines close, all bell */
    {0, MV_PHASE,  0.95f, 1.10f, 1.0f, 0.38f, 0.70f, 0.60f,  40.0f,  9000.0f, 0.4f},      /* PHASE: four stages, slowly */
    {1, MV_TREM,   0.92f, 1.00f, 1.0f, 5.60f, 0.45f, 0.60f, 120.0f,  6000.0f, 0.4f},      /* WURLY: its own amp and speakers */
    {1, MV_CHORUS, 0.70f, 0.65f, 0.8f, 0.85f, 0.70f, 0.50f, 100.0f,  4200.0f, 0.0f},      /* VELVET: soft reeds, wide */
    {1, MV_TREM,   1.05f, 1.35f, 1.0f, 6.40f, 0.20f, 3.60f, 140.0f,  4800.0f, 0.8f},      /* GRIT: into a small amp, too loud */
    {0, MV_WAH,    0.95f, 1.25f, 1.0f, 0.00f, 0.80f, 1.10f,  60.0f,  9000.0f, 0.3f},      /* WAH: the touch opens it */
    {0, MV_CHORUS, 0.00f, 0.00f, 0.0f, 0.31f, 0.25f, 0.10f,  25.0f, 16000.0f, 0.2f},      /* GRAND: a real one (grand_note) */
};

/* where the tines and the reeds hang, over their mean: as measured, every five keys from B1 (a technician sets each
 * by hand, so no two are quite alike, and an even row of them sounds like a machine) */
static const uint8_t HANG[2][10] = {{200, 95, 72, 56, 125, 78, 62, 66, 46, 60}, {130, 98, 104, 98, 70, 100, 100, 130, 100, 122}};

static struct {
    f32 bark, bell, move, drive; /* the knobs */
    f32 ph, env, off, pedal;
    f32 mv, dr, g_in;            /* eased */
    f32 hp[2], lp[4], sh[2], ap[2][4], fb[2], wah[2][2], w0, a0[2];
} E;

/* ---- one key --------------------------------------------------------------------------
 * v->s: 0,1 the swing (sine, cosine)   2,3 the bell   4,5 the tonebar   6 the swing's size   7 the bell's
 *       8 the tick   9 what the plate hears at rest, slowly   10 where this key's tine hangs   11 its level  12 the tick's low-pass */
static void mochi_block(const Blk *b)
{
    E.bark = exp2fx((b->k[0] - 0.5f) * 2.6f);
    E.bell = b->k[1] * b->k[1] * 4.0f;
    E.move = b->k[2] * 2.0f;
    E.drive = b->k[3];
    E.pedal = b->pedal;
}

/* what the damper takes, dB a second: the core's own fall, which SUSTAIN sets, and no more than felt can */
static inline f32 damper(const Voice *v, const Blk *b, int n)
{
    if (v->stage != 4 || v->env_prev <= 0.0f)
        return 0.0f;
    return clampf((1.0f - v->env / v->env_prev) * 8.686f * b->sr / (f32)n, 0.0f, 90.0f);
}

/* ---- GRAND ----------------------------------------------------------------------------
 * The ninth: a real piano, to have one by. A string's overtones are not quite in tune and each dies at its own speed,
 * so each is a sine that dies, measured every four semitones from a Steinway B (VCSL, CC0), struck softly and hard;
 * over them the first 60 ms of the hammer and the case, as recorded, one for three notes. 5 KB. It is made at half
 * the rate. BARK is how hard the felt is, BELL the hammer; MOTION and DRIVE are the box's, as for the others. */
#define PM 44                    /* the most overtones a note has */
typedef struct PV {
    struct { f32 y1, y2, a, b; } m[PM];          /* y = a y1 - b y2 */
    f32 up[16];                  /* the last sixteen at half the rate, for the way up to the full one */
    f32 w[4], fr, pitch, lp, kl;
    int n, zone, kz, pos, pred, step;            /* pos, pred, step: the knock's decoder */
    uint32_t t;                  /* samples at half the rate since it was struck */
} PV;
/* a voice keeps them in its own string lines, which no other instrument touches while the voice is this one's */
typedef char pv_fits[sizeof(PV) <= sizeof ks_line[0] ? 1 : -1];
#define PV_OF(v) ((PV *)(void *)ks_line[(v)->idx])

static const uint16_t STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
    1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
    12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int8_t INDEX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

static f32 mode_w(const PV *p, int i, f32 pitch) /* an overtone's frequency, in turns a sample at half the rate */
{
    const PZone *z = &p_zones[p->zone];
    return exp2fx((f32)p_modes[z->mode + i].f * (1.0f / 6553.6f) + (pitch - (f32)z->key) * (1.0f / 12.0f)) * (20.0f / 22050.0f);
}

static inline __attribute__((always_inline)) void grand_tune(PV *p, f32 pitch)   /* (in the render, which runs from RAM) */
{
    const PMode *m = &p_modes[p_zones[p->zone].mode];
    int i;
    for (i = 0; i < p->n; i++) {
        f32 w = mode_w(p, i, pitch), q = exp2fx(-0.05f * exp2fx((f32)m[i].d * 0.05f - 0.4f) * (1.442695f / 22050.0f));
        if (w > 0.45f)
            q = 0.0f, w = 0.25f;
        p->m[i].a = 2.0f * q * cos_turns(w);
        p->m[i].b = q * q;
    }
    p->pitch = pitch;
}

static void grand_note(Voice *v, const Blk *b)
{
    PV *p = PV_OF(v);
    const PMode *m;
    f32 pitch = v->target + b->bend, u = clampf(((f32)v->vel - 30.0f) * (1.0f / 85.0f), -0.35f, 1.15f), hard, dark;
    int i;
    hard = clampf(u + (b->k[0] - 0.5f) * 0.8f, 0.0f, 1.0f);
    dark = minf(u, 0.0f) * 2.2f + (b->k[0] - 0.5f) * 1.6f + 0.1f;
    p->zone = iclamp((int)((v->target - (f32)p_zones[0].key) * 0.25f + 0.5f), 0, PZONES - 1);
    p->kz = p->zone / 3;
    p->n = imin(p_zones[p->zone].n, PM);
    m = &p_modes[p_zones[p->zone].mode];
    grand_tune(p, pitch);
    for (i = 0; i < p->n; i++) {
        f32 oct = (f32)m[i].f * (1.0f / 6553.6f) - 4.6f, ph = (f32)m[i].ph * (1.0f / 256.0f), w = mode_w(p, i, pitch), q = sqrtfx(p->m[i].b);
        f32 amp = exp2fx(-lerpf((f32)m[i].as, (f32)m[i].ah, hard) * (1.0f / 12.0f) + maxf(oct, 0.0f) * dark);
        if (q < 0.01f)
            amp = 0.0f, q = 1.0f;
        w = minf(w, 0.45f);
        p->m[i].y1 = amp * cos_turns(fractf(ph - w + 1.0f)) / q;       /* where it was a sample ago, and two */
        p->m[i].y2 = amp * cos_turns(fractf(ph - 2.0f * w + 2.0f)) / (q * q);
    }
    p->t = 0;
    p->pos = p->pred = 0;
    p->step = p_knocks[p->kz].step;
    p->fr = 3.0f;                                /* (three taken up at once: the first is in the middle) */
    p->w[0] = p->w[1] = p->w[2] = p->w[3] = p->lp = 0.0f;
    p->kl = clampf(exp2fx(dark * 1.8f + (hard - 1.0f) * 2.2f), 0.08f, 1.0f);
    for (i = 0; i < 16; i++)
        p->up[i] = 0.0f;
}

static f32 knock(PV *p)                          /* the next sample stored */
{
    int c, sz, e;
    if (p->pos >= PA_N)
        return 0.0f;
    c = p_a[p->kz][p->pos >> 1] >> (p->pos & 1 ? 4 : 0) & 15;
    p->pos++;
    sz = STEP[p->step];
    e = (sz >> 3) + (c & 4 ? sz : 0) + (c & 2 ? sz >> 1 : 0) + (c & 1 ? sz >> 2 : 0);
    p->pred = iclamp(c & 8 ? p->pred - e : p->pred + e, -32768, 32767);
    p->step = iclamp(p->step + INDEX[c & 7], 0, 88);
    return (f32)p->pred;
}

static void grand_render(Voice *v, const Blk *b, f32 *out, int n)
{
    static const f32 H[8] = {0.63009f, -0.19266f, 0.09690f, -0.05256f, 0.02768f, -0.01328f, 0.00537f, -0.00153f};
    PV *p = PV_OF(v);
    f32 pitch = v->pitch + b->bend, half[CTRL / 2], top = 0.0f;
    int i, j, h = n / 2;
    if (absf(pitch - p->pitch) > 0.002f)
        grand_tune(p, pitch);
    for (j = 0; j < h; j++)
        half[j] = 0.0f;
    for (i = 0; i < p->n; i++) {
        f32 y1 = p->m[i].y1, y2 = p->m[i].y2, a = p->m[i].a, c = p->m[i].b;
        for (j = 0; j < h; j++) {
            f32 y = a * y1 - c * y2;
            y2 = y1;
            y1 = y;
            half[j] += y;
        }
        p->m[i].y1 = absf(y1) < 1.0e-9f ? 0.0f : y1;
        p->m[i].y2 = absf(y2) < 1.0e-9f ? 0.0f : y2;
        top = maxf(top, maxf(absf(y1), absf(y2)));
    }
    for (j = 0; j < h && p->t + (uint32_t)j < 44u; j++)                /* 2 ms from nothing, as they were measured */
        half[j] *= 0.5f - 0.5f * cos_turns((f32)(p->t + (uint32_t)j) * (0.5f / 44.0f));
    p->t += (uint32_t)h;
    if (v->stage == 4 && top * v->env < 0.0001f)
        v->env = 0.0f;                           /* (rung out: the voice is free) */
    if (p->pos < PA_N) {
        f32 rate = exp2fx((pitch - (f32)p_knocks[p->kz].key) * (1.0f / 12.0f)) * 0.5f, g = p_knocks[p->kz].g * (1.0f / 32768.0f) * b->k[1] * 2.2f;
        for (j = 0; j < h; j++) {
            while (p->fr >= 1.0f) {
                p->fr -= 1.0f;
                p->w[0] = p->w[1]; p->w[1] = p->w[2]; p->w[2] = p->w[3];
                p->w[3] = knock(p);
            }
            p->lp += p->kl * (lerpf(p->w[1], p->w[2], p->fr) - p->lp);
            half[j] += p->lp * g;
            p->fr += rate;
        }
    }
    for (j = 0; j < h; j++) {                    /* up to the full rate: each one, and halfway to the next */
        f32 y = 0.0f;
        for (i = 15; i > 0; i--)
            p->up[i] = p->up[i - 1];
        p->up[0] = half[j] * 2.2f;
        for (i = 0; i < 8; i++)
            y += H[i] * (p->up[7 - i] + p->up[8 + i]);
        out[2 * j] = p->up[8];
        out[2 * j + 1] = y;
    }
}

/* BAND's chords are these tines and reeds too, each of its styles on one of them: without the box, and its knobs its own */
#define BANDS(v) (PART_INST((v)->part) == I_BAND)
static inline const Kind *kind_of(const Voice *v, const Blk *b)
{
    static const uint8_t KEYS[8] = {1, 0, 5, 4, 4, 2, 6, 1};     /* LO-FI SUITCASE, SOUL STAGE, BOSSA VELVET, DISCO WURLY ... */
    return &KIND[BANDS(v) ? KEYS[b->algo & 7] : (uint32_t)b->algo < NALGO ? b->algo : 0];
}

void mochi_note(Voice *v, const Blk *b)
{
    const Kind *K = kind_of(v, b);
    f32 x = (f32)v->vel * (1.0f / 127.0f), key = v->target, a, hang;
    uint32_t h = (uint32_t)(v->note * 2654435761u) >> 8;
    f32 odd = (f32)(h & 0xFFFFu) * (1.0f / 65535.0f) - 0.5f;             /* no two tines hang quite alike: this key's own */
    int hi = iclamp((v->note - 33) / 5, 0, 9);
    if (b->algo == 8) {
        v->u[2] = 1;                             /* (the note says which it is: the knob may be turned under it) */
        grand_note(v, b);
        return;
    }
    hang = (f32)HANG[K->reed][hi] * 0.01f;
    if (K->reed)
        a = 7.0f * exp2fx(-maxf(key - 36.0f, 0.0f) * (1.0f / 19.0f) - maxf(key - 73.0f, 0.0f) * 0.07f);
    else
        a = 5.8f * exp2fx(-maxf(key - 40.0f, 0.0f) * (1.0f / 11.0f) + maxf(key - 76.0f, 0.0f) * 0.045f);
    v->s[11] = K->reed ? 1.0f / (0.55f + minf(a, 3.2f) * 0.42f) : 1.0f / (0.22f + a * 0.48f);       /* (the high tines hardly swing: brought up level, as the pickups are set to) */
    a *= K->swing * (BANDS(v) ? 1.0f : E.bark) * x * sqrtfx(x);
    v->u[2] = 0;
    v->s[0] = 0.0f; v->s[1] = 1.0f;
    v->s[2] = 0.0f; v->s[3] = 1.0f;
    v->s[4] = 0.0f; v->s[5] = 1.0f;
    v->s[6] = minf(a, 9.0f);
    v->s[7] = K->bell * (K->reed ? 0.0040f : 0.0060f) * (0.35f + 0.65f * x) * (1.0f + a);
    v->s[8] = x * x * 0.05f;
    v->s[10] = K->off * hang * (1.0f + odd * 0.16f);
    v->s[12] = 0.0f;
    a = 1.0f + v->s[10] * v->s[10];
    v->s[9] = rsqrtf(a) / a;
    v->u[0] = h | 1u;
    v->u[1] = 0;
}

static inline void turn(f32 *s, f32 c, f32 n)    /* a sine and its cosine, one sample on */
{
    f32 x = s[0] * c + s[1] * n;
    s[1] = s[1] * c - s[0] * n;
    s[0] = x;
}

H1_RAM void mochi_render(Voice *v, const Blk *b, f32 *out, int n)
{
    const Kind *K = kind_of(v, b);
    f32 key = v->pitch + b->bend, w = minf(mtof(key) * b->isr, 0.4f), wb = w * (K->reed ? 4.7f : 7.3f), wt = w + 0.55f * b->isr;
    f32 c0 = cos_turns(w), s0 = tsin(w), c2 = cos_turns(wt), s2 = tsin(wt), c1, s1, iw, ib, dbs, kd, kb, off = v->s[10], lev, kt, tk, bell = E.bell;
    int i;
    v->vk = 1.0f;                                /* (the touch is in the swing: neither the core's low-pass nor its gain) */
    if (v->u[2]) {
        grand_render(v, b, out, n);
        return;
    }
    v->vamp = 1.0f;
    if (wb > 0.45f) wb = 0.45f, v->s[7] = 0.0f;
    c1 = cos_turns(wb); s1 = tsin(wb);
    dbs = K->reed ? 3.0f * exp2fx((key - 36.0f) * (1.0f / 17.0f)) : 2.0f * exp2fx((key - 29.0f) * (1.0f / 19.0f));
    dbs += damper(v, b, n);                      /* felt on the steel, so the bark goes before the note */
    if (v->stage == 4 && v->s[6] * v->env < 0.0004f)
        v->env = 0.0f;                           /* (rung out: the voice is free) */
    kd = exp2fx(-dbs * (1.0f / 6.0206f) * b->isr);
    kb = exp2fx(-(K->reed ? 25.0f : 60.0f) * (1.0f / 6.0206f) * b->isr);
    kt = exp2fx(-1.0f / 0.0030f * b->isr);
    tk = minf(1.0f, 0.10f + w * 4.0f);
    iw = K->reed ? 0.0f : 1.0f;
    ib = K->reed ? 0.0f : 7.3f;
    lev = v->s[11] * (K->reed ? 1.45f : 1.5f);
    if (BANDS(v)) {                              /* (K3, CHORDS: how loud they are) */
        bell = 1.0f;
        lev *= b->k[2] * b->k[2] * 1.78f;
    }
    for (i = 0; i < n; i++) {
        f32 u, du, q, y, a = v->s[6], e = v->s[7] * bell, g;
        turn(&v->s[0], c0, s0);
        turn(&v->s[2], c1, s1);
        turn(&v->s[4], c2, s2);
        u = off + a * (v->s[0] + 0.07f * v->s[4]) + e * v->s[2];
        q = rsqrtf(1.0f + u * u);
        q = q * q * q;                           /* (1 + u^2)^-3/2, which both of them come to */
        if (K->reed) {
            v->s[9] += (q - v->s[9]) * 0.0016f;
            y = v->s[9] - q;
        } else {
            du = a * (v->s[1] + 0.07f * v->s[5]) * iw + e * v->s[3] * ib;
            y = -u * du * q;
        }
        v->s[6] = a * kd;
        v->s[7] *= kb;
        v->s[8] *= kt;
        v->s[12] += (noise_s(&v->u[0]) * v->s[8] - v->s[12]) * tk;         /* the hammer's tip, through the harp */
        g = v->u[1] < 48u ? (f32)v->u[1] * (1.0f / 48.0f) : 1.0f;        /* (the tip is on it for a millisecond) */
        v->u[1]++;
        out[i] = (y * g + v->s[12] * bell) * lev;
    }
    /* the sines, held to one (rounding would let them grow) */
    for (i = 0; i < 6; i += 2) {
        f32 r = 1.5f - 0.5f * (v->s[i] * v->s[i] + v->s[i + 1] * v->s[i + 1]);
        v->s[i] *= r;
        v->s[i + 1] *= r;
    }
}

/* ---- the amplifier and the box -------------------------------------------------------- */
#define CN 1024
static int16_t c_line[CN];
static uint32_t c_w;

static f32 tapd(f32 d)
{
    uint32_t i = (uint32_t)d;
    f32 f = d - (f32)i, x = f16_get(c_line[(c_w - i) & (CN - 1)]);
    return x + (f16_get(c_line[(c_w - i - 1u) & (CN - 1)]) - x) * f;
}

/* The other strings. With the pedal down the dampers are off all of them, and those that a note's overtones fall on
 * begin to sing: an octave up, a twelfth, two octaves. So it is here: the strings from A4 to C7, each a hair out as a
 * tuner leaves them, moved only by what is played. They come up slowly, outlast the note, and chords that share
 * overtones bloom more than those that do not. At half the rate; every other one to each side. */
#define HN 28
#ifndef HALO
#define HALO 6.0f                /* how readily they are moved */
#endif
static struct { f32 y1, y2, a, b, g; } hs[HN];
static f32 h_at, h_bend, h_last[2];
static int h_on;

static void halo_tune(f32 pedal, f32 bend)
{
    f32 q = exp2fx(-1.442695f / ((0.15f + 2.1f * pedal * pedal) * 22050.0f));
    int i;
    for (i = 0; i < HN; i++) {
        f32 w = (mtof((f32)(69 + i) + bend) + ((i * 5 & 7) < 4 ? 0.22f : -0.31f)) * (1.0f / 22050.0f);
        hs[i].a = 2.0f * q * cos_turns(w);
        hs[i].b = q * q;
        hs[i].g = HALO * tsin(w) * (1.0f / 22050.0f);
    }
    h_at = pedal;
    h_bend = bend;
}

static void halo(const Blk *b, f32 *l, f32 *r, int n)
{
    f32 in[CTRL / 2], o[2][CTRL / 2], lev = E.pedal * sqrtfx(E.pedal);
    int i, j, h = n / 2;
    if (E.pedal <= 0.0f) {
        if (h_on)
            for (i = 0; i < HN; i++)
                hs[i].y1 = hs[i].y2 = 0.0f;
        h_on = 0;
        h_last[0] = h_last[1] = 0.0f;
        return;
    }
    if (!h_on || absf(E.pedal - h_at) > 0.004f || absf(b->bend - h_bend) > 0.02f)
        halo_tune(E.pedal, b->bend);
    h_on = 1;
    for (j = 0; j < h; j++) {
        in[j] = (l[2 * j] + l[2 * j + 1] + r[2 * j] + r[2 * j + 1]) * 0.25f * lev;
        o[0][j] = o[1][j] = 0.0f;
    }
    for (i = 0; i < HN; i++) {
        f32 y1 = hs[i].y1, y2 = hs[i].y2, a = hs[i].a, c = hs[i].b, g = hs[i].g, *q = o[i & 1];
        for (j = 0; j < h; j++) {
            f32 y = a * y1 - c * y2 + g * in[j];
            y2 = y1;
            y1 = y;
            q[j] += y;
        }
        hs[i].y1 = absf(y1) < 1.0e-9f ? 0.0f : y1;
        hs[i].y2 = absf(y2) < 1.0e-9f ? 0.0f : y2;
    }
    for (j = 0; j < h; j++) {
        f32 x = o[0][j] + 0.35f * o[1][j], y = o[1][j] + 0.35f * o[0][j];
        l[2 * j] += (h_last[0] + x) * 0.5f;
        l[2 * j + 1] += x;
        r[2 * j] += (h_last[1] + y) * 0.5f;
        r[2 * j + 1] += y;
        h_last[0] = x;
        h_last[1] = y;
    }
}

static void mochi_post(const Blk *b, f32 *l, f32 *r, int n)
{
    const Kind *K = &KIND[(uint32_t)b->algo < NALGO ? b->algo : 0];
    f32 khp = onepole_k(1.0f / (H1_TAU * K->lo), b->sr), klp = onepole_k(1.0f / (H1_TAU * K->hi), b->sr);
    f32 ksh = onepole_k(1.0f / (H1_TAU * 1800.0f), b->sr), dr, mk, bias, m, lfo, lf2, d[2], a[2], e = 0.0f;
    Svf wf;
    int i, j, move = K->move;
    post_k = klp;
    halo(b, l, r, n);
    E.mv += (minf(K->depth * E.move + (K->depth == 0.0f ? E.move * maxf(E.move - 1.0f, 0.0f) * 0.4f : 0.0f), 1.0f) - E.mv) * 0.02f;
    E.dr += (K->drive * 0.6f + E.drive * E.drive * (6.0f + K->drive * 2.0f) - E.dr) * 0.02f;
    dr = 1.0f + E.dr * 2.2f;
    bias = 0.16f * E.dr / (1.0f + E.dr);         /* (one side gives before the other: warm before it is torn) */
    mk = (1.0f + E.dr * 0.35f) / dr;
    m = E.mv;
    E.ph = fractf(E.ph + K->rate * (0.6f + 0.4f * E.move) * (f32)n * b->isr);
    lfo = tsin(E.ph);
    lf2 = tsin(fractf(E.ph + 0.25f));
    for (i = 0; i < n; i++)
        e = maxf(e, absf(l[i] + r[i]));
    E.env += (e - E.env) * (e > E.env ? 0.20f : 0.0045f);
    d[0] = 330.0f + 150.0f * m * lfo;            /* CHORUS: 4 to 11 ms */
    d[1] = 330.0f + 150.0f * m * lf2;
    if (move == MV_PHASE)
        for (j = 0; j < 2; j++) {                /* PHASE: 250 Hz .. 2.4 kHz, the right a little behind */
            f32 t = tanfx(H1_PI * 780.0f * exp2fx(1.6f * tsin(fractf(E.ph + 0.09f * (f32)j))) * b->isr);
            a[j] = (t - 1.0f) / (t + 1.0f);
        }
    else
        a[0] = a[1] = 0.0f;
    svf_set(&wf, 330.0f * exp2fx(minf(E.env * 4.5f, 1.0f) * 3.1f * minf(E.move, 1.4f)), 2.6f, b->isr);
    for (i = 0; i < n; i++) {
        f32 x[2], y;
        x[0] = l[i]; x[1] = r[i];
        for (j = 0; j < 2; j++) {
            y = x[j];
            E.hp[j] += (y - E.hp[j]) * khp;
            y -= E.hp[j];
            if (move == MV_WAH) {                /* before the amplifier, as a pedal is */
                f32 lo, bp;
                SVF_TICK(wf, E.wah[j], y, lo, bp);
                y = lerpf(y, bp * 0.9f + lo * 0.55f, minf(m * 1.15f, 1.0f));
            }
            y = (softclip(y * dr + bias) - softclip(bias)) * mk;
            E.sh[j] += (y - E.sh[j]) * ksh;
            y += (y - E.sh[j]) * K->air;
            E.lp[j] += (y - E.lp[j]) * klp;
            E.lp[j + 2] += (E.lp[j] - E.lp[j + 2]) * klp;
            x[j] = E.lp[j + 2];
        }
        switch (move) {
        case MV_TREM:
            y = 1.0f - m * (0.5f - 0.5f * lfo);
            E.g_in += (y - E.g_in) * 0.01f;
            x[0] *= E.g_in; x[1] *= E.g_in;
            break;
        case MV_PAN:                             /* (the Suitcase's: a lamp for each side, so it leans over, not a sine) */
            E.g_in += (softclip(lfo * 1.8f) * m - E.g_in) * 0.01f;
            x[0] *= 1.0f + E.g_in; x[1] *= 1.0f - E.g_in;
            break;
        case MV_CHORUS:
            c_line[c_w & (CN - 1)] = f16_put((x[0] + x[1]) * 0.5f);
            E.a0[0] += (d[0] - E.a0[0]) * 0.01f;
            E.a0[1] += (d[1] - E.a0[1]) * 0.01f;
            y = minf(m * 1.2f, 0.8f);
            x[0] = x[0] * (1.0f - 0.3f * y) + tapd(E.a0[0]) * y;
            x[1] = x[1] * (1.0f - 0.3f * y) + tapd(E.a0[1]) * y;
            c_w++;
            break;
        case MV_PHASE:
            for (j = 0; j < 2; j++) {
                int k;
                y = x[j] + E.fb[j] * 0.45f * m;
                for (k = 0; k < 4; k++) {
                    f32 o = a[j] * y + E.ap[j][k];
                    E.ap[j][k] = y - a[j] * o;
                    y = o;
                }
                E.fb[j] = y;
                x[j] = x[j] * (1.0f - 0.25f * m) + y * 0.85f * minf(m * 1.3f, 1.0f);
            }
            break;
        default:
            break;
        }
        l[i] = x[0];
        r[i] = x[1];
    }
    for (j = 0; j < 2; j++) {                    /* (nothing left to ring on as a denormal) */
        if (absf(E.hp[j]) < 1.0e-9f) E.hp[j] = 0.0f;
        if (absf(E.sh[j]) < 1.0e-9f) E.sh[j] = 0.0f;
        if (absf(E.lp[j]) < 1.0e-9f) E.lp[j] = 0.0f;
        if (absf(E.lp[j + 2]) < 1.0e-9f) E.lp[j + 2] = 0.0f;
        if (absf(E.fb[j]) < 1.0e-9f) E.fb[j] = E.ap[j][0] = E.ap[j][1] = E.ap[j][2] = E.ap[j][3] = 0.0f;
    }
}

const InstDef inst_mochi = {
    "MOCHI",
    {255, 104, 160},
    {"BARK", "BELL", "MOTION", "DRIVE"},
    {"STAGE", "SUITCASE", "DYNO", "PHASE", "WURLY", "VELVET", "GRIT", "WAH", "GRAND"},
    {{50, 50, 50, 15}, 0, {0, 50, 30, 32}, {0, 55, 0, 0}, {0, 3, 14, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.27f,
    mochi_block, mochi_note, mochi_render, mochi_post, PICTURE,
};

/* h1 - 808: the drum machine, with its grid on the screen (beat.c). Eleven drums, each made as the machine's circuits
 * make theirs, by formula: a sine that drops as it is struck (the bass drum, the toms), two of them and a burst of
 * noise (the snare), six squares that agree on nothing through a filter (the hats, the cymbal; two of them, the bell),
 * noise through a filter four times over (the clap). The bass drum's DECAY goes on into a bass note, and with SLIDE
 * and a pitch of its own on a step, a line. A drum is one voice, struck again or not; a closed hat shuts the open one.
 *
 *   TUNE    an octave each way       SLIDE   how long it takes from the last hit's pitch to this one's
 *   DECAY   how long it rings        DRIVE   how hard it is pushed
 *   TONE    its brightness, or snap  PUNCH   the knock at the start
 *   LEVEL                            PAN
 *
 * Built with -DH1_808 only: it is not in h1 as it comes.
 */
#include "beat.h"
#ifdef H1_808
#include "dsp.h"

f32 eight_pitch;
static f32 slide_from[NDRUM];
static const uint8_t NOTE[NDRUM] = {36, 38, 41, 47, 50, 37, 39, 56, 49, 46, 42};       /* General MIDI's places for them */
static const f32 BASE[NDRUM] = {48.0f, 180.0f, 82.0f, 122.0f, 168.0f, 1700.0f, 1050.0f, 540.0f, 1.0f, 1.0f, 1.0f};   /* Hz (metal: as it is) */
static const f32 TAU[NDRUM] = {0.42f, 0.060f, 0.17f, 0.14f, 0.12f, 0.014f, 0.085f, 0.13f, 0.62f, 0.17f, 0.026f};     /* s, DECAY half up */
static const f32 AMP[NDRUM] = {1.0f, 0.72f, 0.85f, 0.85f, 0.85f, 0.6f, 1.5f, 1.0f, 1.8f, 2.0f, 2.1f};

int eight_note_of(int d) { return NOTE[d]; }
int eight_drum_of(int note)
{
    int i;
    for (i = 0; i < NDRUM; i++)
        if (NOTE[i] == note)
            return i;
    switch (note) {
    case 35: return D_BD;
    case 40: return D_SD;
    case 43: case 45: return D_LT;
    case 48: return D_HT;
    case 44: return D_CH;
    case 51: case 57: case 59: return D_CY;
    default: return note % NDRUM;
    }
}

static void eight_block(const Blk *b) { (void)b; }

/* s: 0 level, 1 punch (fast), 2 punch (slow), 3 slide, in semitones, 4..5 a filter, 6..7 another or noise's level, 8 the second
 * sine's, 9 its own pitch, 10 shut, 11 seconds since the hit, 12 which drum. ph: 0, 1 the sines. u[0] noise; u[1..2], q the six squares */
static void eight_note(Voice *v, const Blk *b)
{
    int d = eight_drum_of(v->note), i;
    const uint8_t *k = beat.snd[d];
    f32 p = eight_pitch;
    (void)b;
    if (!v->u[0])
        v->u[0] = 0x808A5Du + v->idx * 7919u;
    if (d == D_BD && absf(v->s[0]) > 0.2f && v->last != 0.0f)
        ;                                        /* (the bass goes on from the phase it is at) */
    else
        v->ph[0] = v->ph[1] = 0.0f;
    v->s[0] = 1.0f;
    v->s[1] = v->s[2] = 1.0f;
    v->s[3] = k[S_SLIDE] ? slide_from[d] - p : 0.0f;
    slide_from[d] = p;
    for (i = 4; i < 8; i++)
        v->s[i] = 0.0f;
    v->s[6] = v->s[8] = 1.0f;
    v->s[9] = p;
    v->s[10] = 0.0f;
    v->s[11] = 0.0f;
    v->s[12] = (f32)d;
    for (i = 0; i < 4; i++)
        v->q[i] = rng_next(&v->u[0]);
    v->u[1] = rng_next(&v->u[0]);
    v->u[2] = rng_next(&v->u[0]);
    v->pan = clampf(((f32)k[S_PAN] - 50.0f) * 0.02f, -1.0f, 1.0f);
    v->env = 1.0f;                               /* (it has its own envelope: this one is out of the way) */
    v->stage = 2;
    if (d == D_CH)
        for (i = 0; i < NVOICE; i++)
            if (&voices[i] != v && voices[i].stage && voices[i].note == NOTE[D_OH] && PART_INST(voices[i].part) == INST_808)
                voices[i].s[10] = 1.0f;
}

/* once a block, small and beside the render (RAM can call nothing in the flash) */
typedef struct Run { f32 inc, inc2, k0, k1, k2, kn, kg, g, drive, bias, mk, tone, punch, snap; Svf f; int d; } Run;
#if defined(H1_DEVICE) && !defined(PLAT_HOST)
#define H1_RAM_SMALL __attribute__((section(".c1_text"), noinline, flatten)) SMALL
#else
#define H1_RAM_SMALL
#endif
H1_RAM_SMALL static f32 e2(f32 x) { return exp2fx(x); }
H1_RAM_SMALL static void eight_set(Voice *v, const Blk *b, Run *r, int n)
{
    int d = 0, i;
    const uint8_t *k;
    f32 tune, dec, isr = b->isr, tau, fc = 1000.0f, q = 0.7f;
    for (i = 0; i < NDRUM; i++)
        if (NOTE[i] == v->note)
            break;
    d = i < NDRUM ? i : (int)v->s[12];
    k = beat.snd[d];
    r->d = d;
    tune = ((f32)k[S_TUNE] - 50.0f) * 0.24f + v->s[9] + b->bend;
    if (absf(v->s[3]) > 0.01f) {
        f32 t = (f32)k[S_SLIDE] * 0.01f;
        tune += v->s[3];
        v->s[3] *= e2(-1.4427f * (f32)n * isr / (0.004f + 0.16f * t * t));
    }
    tune = e2(tune * (1.0f / 12.0f));
    dec = ((f32)k[S_DECAY] - 50.0f) * 0.02f;
    tau = TAU[d] * e2(dec * (dec > 0.0f ? (d == D_BD ? 2.6f : 2.2f) : 2.6f));
    if (v->s[10] > 0.0f)
        tau = 0.006f;                            /* the closed hat shut it */
    r->k0 = e2(-1.4427f * isr / tau);
    r->tone = (f32)k[S_TONE] * 0.01f;
    r->punch = (f32)k[S_PUNCH] * 0.01f;
    r->inc = minf(BASE[d] * tune * isr, 0.2f);
    r->k1 = e2(-1.4427f * isr / 0.0045f);
    r->k2 = e2(-1.4427f * isr / 0.024f);
    r->kn = r->inc2 = r->snap = 0.0f;
    r->kg = e2(-1.4427f * isr / 0.0012f);
    if (d == D_SD) {
        r->inc2 = r->inc * 1.86f;
        r->kn = e2(-1.4427f * isr / (0.075f * tau * (1.0f / 0.060f)));
        fc = 1500.0f * tune;
    } else if (d == D_RS) {
        r->inc2 = r->inc * (0.27f + 0.25f * r->tone);
    } else if (d == D_CP)
        fc = BASE[d] * tune * (0.7f + 0.8f * r->tone), q = 1.3f;
    else if (d == D_CB)
        fc = 860.0f * tune * (0.75f + 0.6f * r->tone), q = 1.0f;
    else if (d >= D_CY)
        fc = (d == D_CY ? 5200.0f : 7200.0f) * (0.6f + 0.8f * r->tone), q = 0.9f;
    r->inc2 = minf(r->inc2, 0.3f);
    svf_set(&r->f, fc, q, isr);
    r->drive = 0.55f + 5.0f * (f32)k[S_DRIVE] * 0.01f * (f32)k[S_DRIVE] * 0.01f;
    r->bias = 0.16f * (r->drive - 0.55f);
    r->mk = 1.0f / softclip(0.35f + r->drive);
    r->g = AMP[d] * (f32)k[S_LEVEL] * (f32)k[S_LEVEL] * (1.0f / 6400.0f);
    v->s[11] += (f32)n * isr;
    if (v->s[0] < 0.0004f && v->s[11] > 0.05f) { /* it has rung out */
        v->env = 0.0f;
        v->stage = 4;
    }
    r->snap = tune;
}

H1_RAM static void eight_render(Voice *v, const Blk *b, f32 *out, int n)
{
    Run r;
    int i;
    f32 e = v->s[0], x, lp, bp;
    eight_set(v, b, &r, n);
    if (r.d <= D_RS) {                           /* what is tuned: a sine, or two */
        f32 e1 = v->s[1], es = v->s[2], p = v->ph[0], p2 = v->ph[1], ns = v->s[6], c = v->s[8], hp = v->s[7];
        f32 pf = r.punch * (r.d == D_BD ? 3.0f : 0.8f), ps = r.punch * (r.d == D_BD ? 0.75f : 0.35f);
        for (i = 0; i < n; i++) {
            p += r.inc * (1.0f + pf * e1 + ps * es);
            if (p >= 1.0f) p -= (f32)(int32_t)p;
            x = tsin(p) * e;
            if (r.d == D_SD) {
                f32 w = noise_s(&v->u[0]);
                p2 += r.inc2 * (1.0f + 0.4f * e1);
                if (p2 >= 1.0f) p2 -= (f32)(int32_t)p2;
                hp += (w - hp) * 0.22f;
                x = 0.8f * x + 0.45f * tsin(p2) * e * es + (w - hp) * ns * r.tone * 0.85f;
                ns *= r.kn;
            } else if (r.d == D_RS) {
                p2 += r.inc2;
                if (p2 >= 1.0f) p2 -= 1.0f;
                x = 0.7f * x + 0.6f * tsin(p2) * e + 0.4f * c * noise_s(&v->u[0]);
            } else {                             /* the click of the beater; and a tom's skin */
                f32 w = noise_s(&v->u[0]);
                x += w * c * r.punch * 0.3f;
                if (r.d != D_BD) {
                    hp += (w - hp) * 0.12f;
                    x += hp * e * r.tone * 0.5f;
                }
            }
            x = (softclip((x + r.bias * e) * r.drive) - softclip(r.bias * e * r.drive)) * r.mk;
            if (r.d == D_BD) {                   /* TONE: how much of what the drive adds is let through */
                lp = v->s[4] + (x - v->s[4]) * (0.06f + 0.7f * r.tone * r.tone);
                v->s[4] = lp;
                x = lp;
            }
            out[i] = x * r.g;
            e *= r.k0; e1 *= r.k1; es *= r.k2; c *= r.kg;
        }
        v->s[1] = e1; v->s[2] = es; v->ph[0] = p; v->ph[1] = p2; v->s[6] = ns; v->s[7] = hp; v->s[8] = c;
    } else if (r.d == D_CP) {                    /* three claps before the clap, each a hundredth of a second */
        f32 t = v->s[11] - (f32)n * b->isr, eb = v->s[1];
        for (i = 0; i < n; i++) {
            f32 w = noise_s(&v->u[0]);
            int k = t < 0.031f ? (int)(t * 97.0f) : 3;
            if (k != (int)v->s[7]) {
                v->s[7] = (f32)k;
                eb = 1.0f;
            }
            SVF_TICK(r.f, &v->s[4], w, lp, bp);
            x = bp * r.f.k * (eb * (0.6f + 0.8f * r.punch) + 0.5f * e);
            out[i] = softclip(x * r.drive * 1.8f) * r.g * r.mk * 0.6f;
            eb *= k < 3 ? r.k1 : r.k2;
            if (k == 3) e *= r.k0;
            t += b->isr;
        }
        v->s[1] = eb;
        (void)lp;
    } else {                                     /* metal */
        f32 inc = 4294967296.0f * b->isr * r.snap, e1 = v->s[1], h = v->s[7];
        uint32_t a0 = v->q[0], a1 = v->q[1], a2 = v->q[2], a3 = v->q[3], a4 = v->u[1], a5 = v->u[2];
        uint32_t i0 = (uint32_t)(540.0f * inc), i1 = (uint32_t)(800.0f * inc), i2 = (uint32_t)(205.3f * inc), i3 = (uint32_t)(304.4f * inc),
                 i4 = (uint32_t)(369.6f * inc), i5 = (uint32_t)(522.7f * inc);
        int bell = r.d == D_CB;
        for (i = 0; i < n; i++) {
            int32_t s;
            a0 += i0; a1 += i1;
            s = (int32_t)(a0 >> 31) + (int32_t)(a1 >> 31);
            if (bell) {
                SVF_TICK(r.f, &v->s[4], (f32)(s - 1), lp, bp);
                x = bp * r.f.k * (0.6f * e + 0.7f * r.punch * e1) + 0.10f * (f32)(s - 1) * e1;
                x = softclip(x * (1.0f + r.drive)) * 0.8f;
            } else {
                a2 += i2; a3 += i3; a4 += i4; a5 += i5;
                s += (int32_t)(a2 >> 31) + (int32_t)(a3 >> 31) + (int32_t)(a4 >> 31) + (int32_t)(a5 >> 31);
                SVF_TICK(r.f, &v->s[4], ((f32)s - 3.0f) * 0.5f, lp, bp);
                x = ((f32)s - 3.0f) * 0.5f - lp - bp * r.f.k * 0.6f;        /* what is above the filter */
                h += (x - h) * 0.45f;
                x = (x - h) * (e + 0.5f * r.punch * e1);
                x = softclip(x * (1.1f + r.drive));
            }
            out[i] = x * r.g;
            e *= r.k0; e1 *= bell ? r.k2 : r.k1;
        }
        v->q[0] = a0; v->q[1] = a1; v->q[2] = a2; v->q[3] = a3; v->u[1] = a4; v->u[2] = a5;
        v->s[1] = e1; v->s[7] = h;
    }
    v->s[0] = e;
}

const InstDef inst_eight = {
    "808",
    {255, 70, 70},
    {"TUNE", "DECAY", "TONE", "LEVEL"},
    {"BEAT 1", "BEAT 2", "BEAT 3", "BEAT 4", "BEAT 5", "BEAT 6", "BEAT 7", "BEAT 8"},
    {{50, 45, 35, 85}, 0, {0, 50, 100, 50}, {0, 55, 0, 0}, {0, 3, 8, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.7f,
    eight_block, eight_note, eight_render, 0, beat_draw,
};
#endif

/* h1 - more mock-ups of a picture for MOCHI: not in the firmware. Nothing here answers a key with an event of
 * its own: the notes that sound together make one shape, and it moves as the sound does, quick to start and slow to go.
 *   calm SCENE OUTDIR FPS SECONDS < events       SCENE 0 the tine, 1 the moon cat, 2 the puffs;
 *                                                full screen: 3 the big fluff, 4 the jellyfish, 5 the sheep hills, 6 bedtime,
 *                                                7 the little house, 8 the otters, 9 the bath;
 *                                                in one ink: 10 the mane, 11 the rainbow planet, 12 the carousel;
 *                                                the kitten's village: 13 the garden, 14 music night,
 *                                                15 walked about in
 *   an event a line: seconds, key, velocity, seconds held, 1 if it is the melody's */
#include <stdio.h>
#include <stdlib.h>
#include "../../core/gfx.h"

#define NE 128
static struct { f32 t, len; int key, vel, mel; } ev[NE];
static int nev;
static f32 T, DT;
static f32 hs(uint32_t x) { x = x * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (f32)(x >> 8) * (1.0f / 16777216.0f); }

/* the swing of a tine as core/inst_mochi.c has it: how far for this key and touch, and how fast it dies */
static f32 swing(int e, f32 t)
{
    f32 a = t - ev[e].t, key = (f32)ev[e].key, x = (f32)ev[e].vel / 127.0f, db;
    if (a < 0.0f) return 0.0f;
    db = 2.0f * exp2fx((key - 29.0f) / 19.0f) * a;
    if (a > ev[e].len) db += 75.0f * (a - ev[e].len);
    return 5.8f * exp2fx(-maxf(key - 40.0f, 0.0f) / 11.0f) * x * sqrtfx(x) * exp2fx(-db / 6.02f) * minf(1.0f, a * 30.0f);
}
/* how loud it is to the eye, 0..1 */
static f32 loud(int e, f32 t)
{
    f32 a = t - ev[e].t, x = (f32)ev[e].vel / 127.0f;
    if (a < 0.0f) return 0.0f;
    return (0.25f + 0.75f * x) * exp2fx(-a * 0.42f) * (a > ev[e].len ? exp2fx(-(a - ev[e].len) * 5.0f) : 1.0f) * minf(1.0f, a * 16.0f);
}

/* ---- 0: the tine ------------------------------------------------------------------------- */
#define NT 7
#define HANG 0.9f
static struct { int e; f32 x, a, ph, glow; } tn[NT];
static f32 pick(f32 ph, f32 a) { f32 u = HANG + a * sin_turns(ph), q = 1.0f / sqrtfx(1.0f + u * u); return -u * a * cos_turns(ph) * q * q * q; }
static f32 key_x(f32 k) { return 22.0f + (k - 36.0f) * (196.0f / 41.0f); }
/* slowed so an eye can follow, and every tine by the same amount: what beats and locks in the chord does so here */
static f32 slow_hz(int k) { return 0.62f * exp2fx((f32)(k - 48) / 12.0f); }
static void tine(void)
{
    static int first = 1;
    static f32 wave_g = 1.0f;
    f32 p[2 * 121], top = 0.0f;
    int i, k, n;
    if (first) for (first = 0, i = 0; i < NT; i++) tn[i].e = -1;
    for (k = 0; k < nev; k++) if (T >= ev[k].t && T < ev[k].t + DT) {
        int b = 0;
        for (i = 0; i < NT; i++) if (tn[i].e >= 0 && ev[tn[i].e].key == ev[k].key) break;
        if (i == NT) { for (i = 1; i < NT; i++) if ((tn[i].e < 0 ? -1.0f : tn[i].a) < (tn[b].e < 0 ? -1.0f : tn[b].a)) b = i; i = b; tn[i].ph = 0.0f; }
        tn[i].e = k;
        tn[i].x = key_x((f32)ev[k].key);
    }
    for (i = 0; i < NT; i++) if (tn[i].e >= 0) {
        f32 w = swing(tn[i].e, T);
        tn[i].a += (w - tn[i].a) * minf(1.0f, DT * (w > tn[i].a ? 40.0f : 14.0f));
        tn[i].ph = fractf(tn[i].ph + DT * slow_hz(ev[tn[i].e].key));
    }
    g_mode(G_MAX);
    /* what the pickups hear, added up: one picture of the chord, turning over slowly. Soft it is round; hard it folds */
    for (k = 0; k <= 120; k++) {
        f32 y = 0.0f, u = (f32)k / 120.0f;
        for (i = 0; i < NT; i++) if (tn[i].e >= 0 && tn[i].a > 0.004f) {
            f32 r = exp2fx((f32)(ev[tn[i].e].key - 48) / 12.0f);
            y += pick(fractf(tn[i].ph * 0.25f + r * u * 1.6f + 8.0f), tn[i].a) * (0.7f + 0.3f * minf(tn[i].a, 1.0f)) / (0.35f + 0.30f * tn[i].a);
        }
        p[2 * k] = 2.0f * (f32)k; p[2 * k + 1] = y; top = maxf(top, absf(y));
    }
    {
        f32 all = 0.0f;
        for (i = 0; i < NT; i++) if (tn[i].e >= 0) all += tn[i].a;
        all = minf(1.0f, sqrtfx(all) * 0.36f);
        wave_g += ((0.10f + 0.95f * all) * minf(1.0f, all * 6.0f) / maxf(top, 0.02f) - wave_g) * minf(1.0f, DT * 6.0f);
        for (k = 0; k <= 120; k++) { f32 u = (f32)k / 120.0f; p[2 * k + 1] = 40.0f - 27.0f * p[2 * k + 1] * wave_g * smooth01(minf(u, 1.0f - u) * 5.0f); }
        g_poly(p, 121, 0, 9.0f, 0.03f + 0.10f * all);
        g_poly(p, 121, 0, 4.6f, 0.06f + 0.24f * all);
        g_poly(p, 121, 0, 1.8f, 0.22f + 0.78f * all);
    }
    /* the harp: a rail they are all clamped to */
    g_rect(0.0f, 222.0f, 240.0f, 2.0f, 0.34f);
    g_rect(0.0f, 226.0f, 240.0f, 14.0f, 0.10f);
    for (i = 0; i < NT; i++) {
        f32 key, len, L, tipx, out, live, wpx, now;
        int j, q;
        if (tn[i].e < 0) continue;
        key = (f32)ev[tn[i].e].key; live = minf(1.0f, sqrtfx(tn[i].a) * 1.2f);
        L = 142.0f - (key - 36.0f) * 1.55f; len = L; wpx = minf(15.0f * sqrtfx(tn[i].a), 36.0f);
        now = sin_turns(tn[i].ph);
        out = pick(tn[i].ph, tn[i].a);
        tn[i].glow += (minf(1.0f, absf(out) * 1.3f) - tn[i].glow) * minf(1.0f, DT * 16.0f);
        /* where it has been: the edges of the swing, where it lingers, come out brightest by themselves */
        n = wpx > 1.0f ? 8 + (int)(wpx * 0.8f) : 0;
        for (q = 0; q < n; q++) {
            f32 z = 2.0f * ((f32)q + 0.5f) / (f32)n - 1.0f, c = absf(z), sh = (0.10f + 0.36f * c * c * c) * (0.35f + 0.65f * live);
            f32 px = tn[i].x, py = 222.0f;
            for (j = 1; j <= 6; j++) {
                f32 u = (f32)j / 6.0f, b = u * u * (3.0f - u) * 0.5f, x = tn[i].x + z * wpx * b, y = 222.0f - len * u;
                g_line(px, py, x, y, 2.0f, sh);
                px = x; py = y;
            }
        }
        g_mode(G_MAX);
        {
            f32 q2[2 * 9];
            for (j = 0; j <= 8; j++) { f32 u = (f32)j / 8.0f, b = u * u * (3.0f - u) * 0.5f; q2[2 * j] = tn[i].x + now * wpx * b; q2[2 * j + 1] = 222.0f - len * u; }
            g_poly(q2, 9, 0, 4.2f, 0.20f + 0.62f * live);
            g_poly(q2, 9, 0, 1.4f, 0.24f + 0.76f * live);
            tipx = q2[16];
            g_disc(tipx, 222.0f - len, 3.6f, 0.24f + 0.76f * live);
        }
        g_rect(tn[i].x - 4.0f, 214.0f, 8.0f, 12.0f, 0.42f);
        /* the pickup: a magnet a little to one side. It lights as the tine goes by, which is the whole sound */
        {
            f32 mx = tn[i].x + 4.5f, my = 222.0f - len - 10.0f, g = tn[i].glow;
            g_glow(mx, my - 3.0f, 16.0f + 44.0f * g, 0.80f * g);
            for (j = 1; j <= 3; j++) g_arc(mx, my - 3.0f, 5.0f + 6.5f * (f32)j + 5.0f * g, 0.08f, 0.42f, 1.2f, (0.05f + 0.60f * g) * (1.0f - 0.25f * (f32)j));
            g_disc(mx, my - 3.0f, 5.4f, 0.20f + 0.35f * live + 0.45f * g);
            g_disc(mx, my - 3.0f, 2.6f, 0.30f + 0.30f * live + 0.40f * g);
        }
    }
}

/* ---- 1: the moon cat --------------------------------------------------------------------- */
#define SX 120.0f
#define SY 112.0f
#define TURN 34.0f                /* seconds the sky takes to go round */
#define NH 160
static f32 trail[NH];            /* the melody's height, a frame at a time: the tail wears the last of it */
static int trail_n;
static f32 mel_y, mel_v, gx, gy, lean, lean_v, ear, ear_v, lid, mood, breath;
static f32 hist(f32 sec) { f32 k = sec / DT; int i = (int)k; f32 f = k - (f32)i; if (i > NH - 2) { i = NH - 2; f = 1.0f; } return lerpf(trail[(trail_n - i + 8 * NH) % NH], trail[(trail_n - i - 1 + 8 * NH) % NH], f); }
static void star_at(int e, f32 *x, f32 *y)
{
    f32 a = -0.10f - (T - ev[e].t) / TURN, r = 56.0f + (f32)(ev[e].key - 36) * 1.22f;
    *x = SX + r * cos_turns(fractf(a + 8.0f)); *y = SY + r * sin_turns(fractf(a + 8.0f));
}
static void cat(void)
{
    f32 lv = 0.0f, tgt = 0.0f, hit = 0.0f, bx, hx, hy, tilt, d;
    int k, j, last = -1, pm = -1, newest = -1;
    for (k = 0; k < nev; k++) {
        if (T < ev[k].t) continue;
        lv += loud(k, T) * 0.3f;
        if (ev[k].mel && (newest < 0 || ev[k].t >= ev[newest].t)) newest = k;
        if (T < ev[k].t + DT) hit = maxf(hit, (f32)ev[k].vel / 127.0f);
    }
    lv = minf(lv, 1.0f);
    if (newest >= 0) tgt = clampf(((f32)ev[newest].key - 69.0f) / 9.0f, -1.2f, 1.2f) * (0.35f + 0.65f * minf(1.0f, loud(newest, T) * 2.2f));
    spring_z(&mel_y, &mel_v, tgt, 7.0f, 0.62f, DT);
    trail_n = (trail_n + 1) % NH; trail[trail_n] = mel_y;
    mood += (lv - mood) * DT * 1.6f;
    breath = fractf(breath + DT * (0.20f + 0.10f * mood));
    ear_v += hit * hit * 16.0f;
    spring_z(&ear, &ear_v, 0.0f, 15.0f, 0.35f, DT);
    spring_z(&lean, &lean_v, mel_y * 0.8f, 3.6f, 0.6f, DT);
    lid += ((0.18f + 1.05f * minf(1.0f, lv * 1.6f)) - lid) * DT * (lv > lid ? 5.0f : 1.3f);

    g_mode(G_MAX);
    /* the sky: it turns round the moon, and it is made of what has been played. A pitch heard again lights its old stars */
    g_glow(SX, SY, 112.0f, 0.30f + 0.12f * mood);
    for (k = 0; k < 40; k++) { f32 a = hs((uint32_t)k * 5u + 3u) - T / TURN, r = 60.0f + 115.0f * hs((uint32_t)k * 7u + 2u); g_disc(SX + r * cos_turns(fractf(a + 8.0f)), SY + r * sin_turns(fractf(a + 8.0f)), 0.8f, 0.24f + 0.14f * sin_turns(T * 0.23f + hs((uint32_t)k))); }
    for (k = 0; k < nev; k++) {
        f32 x, y, x2, y2, age = T - ev[k].t, again = 0.0f, keep;
        if (age < 0.0f) continue;
        keep = (1.0f - smooth01((age - 20.0f) / 10.0f)) * (0.35f + 0.65f * (f32)ev[k].vel / 127.0f);
        for (j = 0; j < nev; j++) if (T >= ev[j].t && (ev[j].key - ev[k].key) % 12 == 0) again = maxf(again, loud(j, T));
        star_at(k, &x, &y);
        d = minf(1.0f, again * 1.5f) * (age < 1.5f ? 1.0f : 0.75f) * (ev[k].mel ? 1.0f : 0.55f);
        g_glow(x, y, 4.0f + 11.0f * d, 0.16f * keep + 0.42f * d);
        g_disc(x, y, 1.2f + 1.7f * d * (ev[k].mel ? 1.0f : 0.7f), minf(1.0f, 0.45f * keep + 0.7f * d));
        if (d > 0.35f) { f32 l = 7.0f * d; g_line(x - l, y, x + l, y, 1.0f, 0.7f * d); g_line(x, y - l, x, y + l, 1.0f, 0.7f * d); }
        if (ev[k].mel) {                         /* a phrase is joined up into a constellation */
            if (pm >= 0 && ev[k].t - ev[pm].t < 2.2f) { f32 u = ease_out(minf(1.0f, age * 2.5f)); star_at(pm, &x2, &y2); g_line(x2, y2, lerpf(x2, x, u), lerpf(y2, y, u), 1.1f, 0.50f * keep + 0.10f); }
            pm = k; last = k;
        }
    }
    g_mode(G_PAINT);
    g_disc(SX, SY, 46.0f, 0.80f + 0.12f * mood);
    g_disc(SX - 17.0f, SY - 19.0f, 7.0f, 0.74f + 0.12f * mood); g_disc(SX + 20.0f, SY - 27.0f, 4.0f, 0.75f + 0.12f * mood); g_disc(SX - 28.0f, SY + 5.0f, 4.0f, 0.75f + 0.12f * mood);
    /* a roof */
    { f32 q[8]; q[0] = -10.0f; q[1] = 226.0f; q[2] = 120.0f; q[3] = 207.0f; q[4] = 250.0f; q[5] = 226.0f; q[6] = 120.0f; q[7] = 300.0f; g_fill(q, 4, 0.07f); g_line(-10.0f, 226.0f, 120.0f, 207.0f, 2.0f, 0.24f); g_line(120.0f, 207.0f, 250.0f, 226.0f, 2.0f, 0.24f); }
    if (last >= 0) { f32 x, y; star_at(last, &x, &y); d = sqrtfx((x - 120.0f) * (x - 120.0f) + (y - 138.0f) * (y - 138.0f)) + 1.0f; x = (x - 120.0f) / d; y = (y - 138.0f) / d; if (lv < 0.06f) { x *= 0.2f; y = 0.4f; } gx += (x - gx) * DT * 5.0f; gy += (y - gy) * DT * 5.0f; }
    bx = 120.0f + lean * 3.0f; hx = 120.0f + lean * 8.0f + gx * 2.5f; hy = 139.0f - 1.6f * sin_turns(breath) - 3.0f * mood + gy * 1.5f; tilt = lean * 0.030f + gx * 0.012f;
    /* the tail: a wave that starts at the cat and runs out to the tip, so its shape is the tune's last second and a half */
    {
        f32 x = bx + 22.0f, y = 205.0f, a = 0.02f, p[2 * 19];
        p[0] = x; p[1] = y;
        for (k = 1; k < 19; k++) {
            f32 u = (f32)k / 18.0f, h = hist(u * 1.5f), idle = 0.022f * sin_turns(T * 0.17f - u * 0.8f);
            a = -0.03f - 0.17f * smooth01(u * 1.5f) + 0.05f * u - h * 0.15f * (0.25f + u) + idle * (0.4f + u);
            x += 5.6f * cos_turns(fractf(a + 4.0f)); y += 5.6f * sin_turns(fractf(a + 4.0f)) + 0.2f;
            p[2 * k] = x; p[2 * k + 1] = y;
        }
        for (k = 1; k < 19; k++) g_line(p[2 * k - 2], p[2 * k - 1], p[2 * k], p[2 * k + 1], 12.0f - 0.16f * (f32)k, 0.36f);
        for (k = 1; k < 19; k++) g_line(p[2 * k - 2], p[2 * k - 1], p[2 * k], p[2 * k + 1], 9.0f - 0.16f * (f32)k, 0.10f);
        g_disc(p[36], p[37], 4.0f, 0.34f);
    }
    {                                            /* the cat, dark against the moon, its edge lit by it */
        int pass;
        for (pass = 0; pass < 2; pass++) {
            f32 o = pass ? 0.0f : 1.7f, ink = pass ? 0.10f : 0.42f + 0.2f * mood, sw = 1.0f + 0.012f * sin_turns(breath);
            g_ellipse(bx, 190.0f, 25.0f * sw + o, 27.0f + o, 0.0f, ink);
            g_ellipse(lerpf(bx, hx, 0.5f), 167.0f, 17.5f * sw + o, 21.0f + o, 0.0f, ink);
            g_ellipse(hx, hy, 25.0f + o, 20.5f + o, 0.0f, ink);
            for (k = -1; k <= 1; k += 2) {
                f32 s = (f32)k, tw = ear * 0.05f + maxf(0.0f, s * lean) * 0.020f, ca = cos_turns(fractf(tilt + 1.0f)), sa = sin_turns(fractf(tilt + 1.0f)), q[6];
                static const f32 P[3][2] = {{23.0f, -7.0f}, {5.0f, -18.0f}, {19.5f, -36.0f}};
                for (j = 0; j < 3; j++) { f32 X = s * (P[j][0] + (j == 2 ? tw * 90.0f : 0.0f)), Y = P[j][1] + (j == 2 ? absf(tw) * 30.0f : 0.0f) - (j == 2 ? o * 1.6f : 0.0f); X += s * o * (j == 0 ? 1.0f : j == 1 ? -1.0f : 0.3f); q[2 * j] = hx + X * ca - Y * sa; q[2 * j + 1] = hy + X * sa + Y * ca; }
                g_fill(q, 3, ink);
            }
        }
        for (k = -1; k <= 1; k += 2) {           /* eyes: they go to the newest star, and close as it all dies away */
            f32 s = (f32)k, ex = hx + s * 9.6f, ey = hy + 0.5f + s * tilt * 50.0f, o = clampf(lid, 0.0f, 1.0f), pr = 2.2f + 2.2f * minf(1.0f, lv);
            if (o < 0.24f) { g_arc(ex, ey - 1.5f, 5.0f, 0.06f, 0.44f, 1.8f, 0.80f); continue; }
            g_ellipse(ex, ey, 6.4f, 6.6f, 0.0f, 0.93f);
            g_disc(ex + gx * 2.3f, ey + gy * 2.3f, pr, 0.05f);
            g_disc(ex + gx * 2.3f - 1.4f, ey + gy * 2.3f - 1.6f, 1.0f, 1.0f);
            g_ellipse(ex, ey - 13.6f * o - 1.0f + 0.4f, 9.2f, 7.4f, 0.0f, 0.10f);      /* the lid, coming down */
        }
        g_fill((f32[6]){hx - 2.2f + gx, hy + 7.0f, hx + 2.2f + gx, hy + 7.0f, hx + gx, hy + 9.4f}, 3, 0.55f);
        for (k = -1; k <= 1; k += 2) { f32 s = (f32)k; g_line(hx + s * 14.0f, hy + 7.0f, hx + s * 31.0f, hy + 4.5f - 1.5f * mood, 0.9f, 0.40f); g_line(hx + s * 14.0f, hy + 9.5f, hx + s * 30.0f, hy + 11.0f, 0.9f, 0.40f); }
        g_ellipse(bx - 9.0f, 213.0f, 7.5f, 4.6f, 0.0f, 0.16f); g_ellipse(bx + 9.0f, 213.0f, 7.5f, 4.6f, 0.0f, 0.16f);
    }
}

/* ---- 2: the puffs ------------------------------------------------------------------------ */
#define NP 40
static struct { f32 x, y, vx, vy, u, uv, r, tone, blink; } pf[NP];
static f32 form[13], spin, awake_, wide;
/* a chord as a flower: its third says how many petals (minor six, major five, neither four), a tritone in it seven,
 * a seventh or a ninth folds every petal in two; how open it is, how loud it is */
static void puffs(void)
{
    static int first = 1;
    f32 want[13], lv = 0.0f, bassl = 0.0f;
    int i, k, s, low = 999, ord[NP];
    f32 has[12] = {0.0f};
    if (first) for (first = 0, i = 0; i < NP; i++) { pf[i].r = 6.0f + 2.6f * hs((uint32_t)i + 9u); pf[i].x = 14.0f + 212.0f * hs((uint32_t)i * 3u); pf[i].y = 212.0f; pf[i].tone = 0.50f + 0.30f * hs((uint32_t)i + 77u); pf[i].blink = 4.0f * hs((uint32_t)i + 5u); }
    for (k = 0; k < 13; k++) want[k] = 0.0f;
    for (k = 0; k < nev; k++) if (loud(k, T) > 0.05f && ev[k].key < low) low = ev[k].key;
    for (k = 0; k < nev; k++) {
        f32 l = loud(k, T);
        if (l <= 0.0f) continue;
        lv += l * 0.32f;
        if (!ev[k].mel) { int d = (ev[k].key - low + 120) % 12; has[d] = maxf(has[d], l); if (ev[k].key == low) bassl = l; }
        if (T < ev[k].t + DT) {                  /* a note goes in at its own place in the ring, and runs round it both ways */
            f32 at = fractf((f32)ev[k].key / 12.0f + 0.25f) * (f32)NP, v = (f32)ev[k].vel / 127.0f;
            for (i = 0; i < NP; i++) { f32 dd = absf((f32)i - at); dd = minf(dd, (f32)NP - dd); pf[i].uv += (ev[k].mel ? 210.0f : 60.0f) * v * exp2fx(-dd * dd * 0.28f); }
        }
    }
    lv = minf(lv, 1.0f);
    {
        f32 any = maxf(has[0], 0.02f), tr = has[4] > 0.0f && has[10] > 0.0f ? minf(has[4], has[10]) : 0.0f;
        want[7] = minf(1.0f, tr / any); want[6] = minf(1.0f, has[3] / any); want[5] = minf(1.0f, maxf(0.0f, has[4] - tr) / any);
        want[4] = maxf(0.0f, (lv > 0.05f ? 1.0f : 0.0f) - want[5] - want[6] - want[7]);
        want[1] = minf(1.0f, maxf(maxf(has[10], has[11]), has[2]) / any);
    }
    awake_ += ((lv > 0.09f ? 1.0f : 0.0f) - awake_) * DT * (lv > 0.09f ? 2.2f : 0.9f);
    for (k = 0; k < 13; k++) form[k] += (want[k] - form[k]) * DT * 2.6f;
    wide += ((0.55f + 0.45f * lv + 0.12f * bassl) - wide) * DT * 2.0f;
    spin = fractf(spin + DT * (0.012f + 0.035f * lv));
    for (s = 0; s < 3; s++) {                    /* the wave, round the ring from each to the next */
        f32 dt = DT / 3.0f, acc[NP];
        for (i = 0; i < NP; i++) acc[i] = 210.0f * (pf[(i + 1) % NP].u + pf[(i + NP - 1) % NP].u - 2.0f * pf[i].u) - 14.0f * pf[i].u - 1.7f * pf[i].uv;
        for (i = 0; i < NP; i++) { pf[i].uv += acc[i] * dt; pf[i].u += pf[i].uv * dt; }
    }
    for (i = 0; i < NP; i++) {
        f32 th = fractf((f32)i / (f32)NP + spin), r = 1.0f, tx, ty, w = awake_, k1 = 9.0f + 7.0f * hs((uint32_t)i + 31u), hx = 14.0f + 212.0f * ((f32)i + 0.5f) / (f32)NP, hy;
        for (k = 4; k < 8; k++) { f32 a = (f32)k * (th - 0.4f * spin) + 0.25f; r += (0.12f + 0.16f * lv) * form[k] * (cos_turns(fractf(a + 8.0f)) - 0.42f * form[1] * cos_turns(fractf(2.0f * a + 16.0f))); }
        r = r * 78.0f * wide + pf[i].u * 1.3f;
        tx = 120.0f + r * cos_turns(th); ty = 114.0f + r * 0.93f * sin_turns(th) + 2.5f * sin_turns(T * 0.15f + hs((uint32_t)i));
        hy = 226.0f - pf[i].r - 13.0f * (f32)((i * 5) % 3 == 0) + 0.7f * sin_turns(T * 0.22f + 0.1f * (f32)i);
        w = smooth01(clampf(awake_ * 1.7f - 0.7f * hs((uint32_t)i + 3u), 0.0f, 1.0f));       /* (they do not all get up at once) */
        tx = lerpf(hx, tx, w); ty = lerpf(hy, ty, w);
        pf[i].vx += ((tx - pf[i].x) * k1 - pf[i].vx * 5.0f) * DT; pf[i].vy += ((ty - pf[i].y) * k1 - pf[i].vy * 5.0f) * DT;
        pf[i].x += pf[i].vx * DT; pf[i].y += pf[i].vy * DT;
        if ((pf[i].blink -= DT) < 0.0f) pf[i].blink = 2.5f + 4.0f * hs((uint32_t)(i + (int)(T * 30.0f)));
        ord[i] = i;
    }
    g_mode(G_MAX);
    g_glow(120.0f, 114.0f, 60.0f + 60.0f * lv, 0.10f + 0.24f * lv);
    for (i = 0; i < NP; i++) g_line(pf[i].x, pf[i].y, pf[(i + 1) % NP].x, pf[(i + 1) % NP].y, 1.3f, 0.30f * awake_);     /* (the ring they are holding, just seen) */
    g_mode(G_PAINT);
    for (i = 1; i < NP; i++) { int o = ord[i]; for (k = i; k > 0 && pf[ord[k - 1]].y > pf[o].y; k--) ord[k] = ord[k - 1]; ord[k] = o; }
    for (k = 0; k < NP; k++) {
        f32 lit, r, lx, ly, x, y, sp, sq;
        i = ord[k];
        lit = clampf(pf[i].u * 0.05f, -0.3f, 1.0f); r = pf[i].r * (1.0f + 0.42f * lit); x = pf[i].x; y = pf[i].y;
        sp = sqrtfx(pf[i].vx * pf[i].vx + pf[i].vy * pf[i].vy) + 8.0f; lx = pf[i].vx / sp; ly = pf[i].vy / sp; sq = 1.0f + 0.05f * sin_turns(T * 0.3f + hs((uint32_t)i));
        {                                        /* a sprout, that bends the way it is going */
            f32 sx = x - lx * 4.0f + 0.8f * sin_turns(T * 0.25f + hs((uint32_t)i)), sy = y - r - 4.6f - 2.0f * maxf(lit, 0.0f);
            g_line(x, y - r * 0.8f, sx, sy, 1.5f, 0.42f);
            g_ellipse(sx - 2.7f, sy - 0.9f, 2.9f, 1.7f, 0.0f, 0.52f + 0.4f * maxf(lit, 0.0f)); g_ellipse(sx + 2.7f, sy - 0.9f, 2.9f, 1.7f, 0.0f, 0.52f + 0.4f * maxf(lit, 0.0f));
        }
        g_ellipse(x, y, r * sq, r / sq, 0.0f, minf(1.0f, pf[i].tone + 0.34f * maxf(lit, 0.0f)));
        g_ellipse(x - r * 0.25f, y - r * 0.38f, r * 0.42f, r * 0.28f, 0.0f, minf(1.0f, pf[i].tone + 0.14f + 0.3f * maxf(lit, 0.0f)));
        for (s = -1; s <= 1; s += 2) {
            f32 ex = x + (f32)s * r * 0.34f + lx * r * 0.22f, ey = y + r * 0.06f + ly * r * 0.18f;
            if (awake_ < 0.35f || pf[i].blink < 0.10f) g_arc(ex, ey - 0.8f, r * 0.17f + 0.6f, 0.04f, 0.46f, 1.3f, 0.06f);
            else { g_ellipse(ex, ey, r * 0.15f + 0.5f, r * 0.20f + 0.5f, 0.0f, 0.05f); g_disc(ex - 0.6f, ey - 0.9f, 0.7f, 1.0f); }
        }
        if (lit > 0.25f) g_ellipse(x + lx * r * 0.22f, y + r * 0.42f, r * 0.13f, r * 0.15f, 0.0f, 0.06f);
    }
}

/* The chord as voices: 0 the bass, 1..4 the chord from the bottom up, 5 the melody. Each goes on to its next note from
 * where it is, as voices do. lv: how loud it is now; at: when it was last struck */
#define NVO 6
static struct { f32 key, kv, lv, at, vel; int e; } vo[NVO];
static f32 all_lv;
static void voices(void)
{
    static int first = 1;
    static const f32 K0[NVO] = {40.0f, 54.0f, 58.0f, 62.0f, 66.0f, 71.0f};
    int i, k;
    if (first) for (first = 0, i = 0; i < NVO; i++) { vo[i].key = K0[i]; vo[i].e = -1; vo[i].at = -9.0f; }
    for (k = 0; k < nev; k++) if (T >= ev[k].t && T < ev[k].t + DT) {
        int r = 0;
        if (ev[k].mel) i = 5;
        else {                                   /* its place in its own chord: they are struck within a beat of each other */
            for (i = 0; i < nev; i++) if (!ev[i].mel && absf(ev[i].t - ev[k].t) < 0.35f && ev[i].key < ev[k].key) r++;
            i = r > 4 ? 4 : r;
        }
        vo[i].e = k; vo[i].at = T; vo[i].vel = (f32)ev[k].vel / 127.0f;
    }
    all_lv = 0.0f;
    for (i = 0; i < NVO; i++) {
        f32 l = vo[i].e >= 0 ? loud(vo[i].e, T) : 0.0f;
        if (vo[i].e >= 0) spring_z(&vo[i].key, &vo[i].kv, (f32)ev[vo[i].e].key, 5.0f, 0.9f, DT);
        vo[i].lv += (l - vo[i].lv) * minf(1.0f, DT * (l > vo[i].lv ? 14.0f : 4.0f));
        all_lv += vo[i].lv * 0.30f;
    }
    all_lv = minf(all_lv, 1.0f);
}
/* how far round from the top, in turns, a circle reaches down to h (-1 its top, 1 its bottom) */
static f32 str_acos(f32 h) { f32 a = 0.0f, b = 0.5f; int i; for (i = 0; i < 12; i++) { f32 m = 0.5f * (a + b); if (-cos_turns(m) < h) a = m; else b = m; } return a; }
static void sleepy_eye(f32 x, f32 y, f32 r, f32 open, f32 lx, f32 ly, f32 skin, f32 dark)       /* open 0..1; skin: its lid's */
{
    if (open < 0.2f) { g_arc(x, y - r * 0.3f, r * 0.85f, 0.05f, 0.45f, maxf(1.5f, r * 0.24f), dark); return; }
    g_ellipse(x, y, r, r * 1.04f, 0.0f, dark);
    g_disc(x + lx * r * 0.2f - r * 0.28f, y + ly * r * 0.2f - r * 0.34f, r * 0.34f, 1.0f);
    g_disc(x + lx * r * 0.2f + r * 0.32f, y + ly * r * 0.2f + r * 0.30f, r * 0.17f, 0.9f);
    if (open < 0.97f) {                          /* the lid: the top of the eye, cut straight across */
        f32 p[2 * 13], h = lerpf(0.75f, -1.0f, open), a0 = str_acos(h);
        int k;
        for (k = 0; k < 13; k++) { f32 a = 0.75f + a0 * ((f32)k / 6.0f - 1.0f); p[2 * k] = x + r * 1.10f * cos_turns(fractf(a + 1.0f)); p[2 * k + 1] = y + r * 1.13f * sin_turns(fractf(a + 1.0f)); }
        g_fill(p, 13, skin);
        g_line(p[0], p[1], p[24], p[25], maxf(1.4f, r * 0.13f), dark);
    }
}

/* ---- 3: the big fluff -------------------------------------------------------------------- */
#define FX 24
#define FY 23
static f32 fh[FY][FX], fv[FY][FX];
static f32 fur_x(int i, int j) { return ((f32)i - 0.5f + (j & 1 ? 0.5f : 0.0f)) * 11.0f - 2.0f; }
static f32 fur_y(int j) { return (f32)j * 11.0f - 8.0f; }
static void fluff(void)
{
    static f32 gzx, gzy, lids, happy;
    static const f32 VY[NVO] = {214.0f, 176.0f, 150.0f, 186.0f, 60.0f, 34.0f};
    int i, j, k, s;
    f32 lx, dy = 2.0f * sin_turns(T * 0.16f), ox, oy, op;
    voices();
    for (s = 0; s < 3; s++) {                    /* the fur is one skin: what goes in anywhere runs out through all of it */
        static f32 a[FY][FX];
        f32 dt = DT / 3.0f;
        for (j = 0; j < FY; j++) for (i = 0; i < FX; i++) {
            f32 c = fh[j][i], l = i ? fh[j][i - 1] : c, r = i < FX - 1 ? fh[j][i + 1] : c, u = j ? fh[j - 1][i] : c, d = j < FY - 1 ? fh[j + 1][i] : c;
            a[j][i] = 190.0f * (l + r + u + d - 4.0f * c) - 7.0f * c - 1.5f * fv[j][i];
        }
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0) {                    /* each note a finger, rocking at its own slowed speed: a chord's fingers beat */
            f32 cx = key_x(vo[k].key), since = T - vo[k].at, push = vo[k].lv * 95.0f * sin_turns(fractf(since * slow_hz(48) * exp2fx((vo[k].key - 48.0f) / 24.0f)));
            if (since < 0.12f) push -= 330.0f * vo[k].vel * vo[k].vel + 60.0f;
            for (j = 0; j < FY; j++) for (i = 0; i < FX; i++) { f32 x = (fur_x(i, j) - cx) / 19.0f, y = (fur_y(j) - VY[k]) / 19.0f, d2 = x * x + y * y; if (d2 < 7.0f) a[j][i] += push * exp2fx(-d2 * 1.4f); }
        }
        for (j = 0; j < FY; j++) for (i = 0; i < FX; i++) { fv[j][i] += a[j][i] * dt; fh[j][i] += fv[j][i] * dt; }
    }
    g_mode(G_PAINT);
    g_rect(0.0f, 0.0f, 240.0f, 240.0f, 0.24f);
    for (j = FY - 1; j >= 0; j--) for (i = 0; i < FX; i++) {
        f32 x = fur_x(i, j), y = fur_y(j) + dy * 0.5f, c = fh[j][i], gx1 = (i < FX - 1 ? fh[j][i + 1] : c) - (i ? fh[j][i - 1] : c), gy1 = (j < FY - 1 ? fh[j + 1][i] : c) - (j ? fh[j - 1][i] : c);
        f32 n = hs((uint32_t)(i + 31 * j)), out = (x - 120.0f) / 120.0f, tx = x + 7.0f * out + (n - 0.5f) * 5.0f + clampf(gx1 * 5.0f, -11.0f, 11.0f) + 1.2f * sin_turns(T * 0.2f + n), ty = y + 19.0f + clampf(gy1 * 4.0f + c * 1.5f, -9.0f, 9.0f);
        f32 r = ((x - 120.0f) * (x - 120.0f) + 1.35f * (y - 140.0f) * (y - 140.0f)) / 8600.0f, pale = 0.24f * (1.0f - smooth01(r)), sh = clampf(0.36f + pale + (n - 0.5f) * 0.09f + clampf(c * 0.11f - gy1 * 0.10f - gx1 * 0.05f, -0.20f, 0.40f), 0.16f, 0.97f), q[6];
        q[0] = x - 7.6f; q[1] = y; q[2] = x + 7.6f; q[3] = y; q[4] = tx; q[5] = ty;
        g_ellipse(x, y, 7.4f, 6.0f, 0.0f, sh);
        g_fill(q, 3, sh);
        g_line(x + (tx - x) * 0.25f, y + (ty - y) * 0.25f, x + (tx - x) * 0.82f, y + (ty - y) * 0.82f, 1.1f, minf(1.0f, sh + 0.09f));
    }
    lx = vo[5].e >= 0 ? clampf((key_x(vo[5].key) - 120.0f) / 80.0f, -1.0f, 1.0f) : 0.0f;
    gzx += (lx * (all_lv > 0.05f ? 1.0f : 0.0f) - gzx) * DT * 4.0f; gzy += ((all_lv > 0.05f ? -0.5f : 0.5f) - gzy) * DT * 2.0f;
    op = all_lv < 0.05f ? 0.0f : 0.34f + 0.34f * all_lv + 0.40f * (vo[5].at > 0.0f ? exp2fx(-(T - vo[5].at) * 3.0f) * vo[5].vel : 0.0f);
    lids += (op - lids) * DT * (op > lids ? 5.0f : 1.2f); happy += (all_lv - happy) * DT * 2.0f;
    for (k = -1; k <= 1; k += 2) {               /* the face rides on the fur it sits in */
        f32 sgn = (f32)k; int fi = 11 + k * 4;
        ox = 120.0f + sgn * 46.0f; oy = 112.0f + dy + clampf(fh[11][fi] * 1.2f, -5.0f, 5.0f);
        g_ellipse(ox, oy, 23.5f, 23.5f, 0.0f, 0.70f);
        sleepy_eye(ox, oy, 18.0f, clampf(lids, 0.0f, 1.0f), gzx, gzy, 0.70f, 0.05f);
        g_ellipse(ox + sgn * 21.0f, oy + 27.0f, 12.0f, 7.0f, 0.0f, 0.62f + 0.10f * happy);
        for (i = 0; i < 3; i++) g_line(ox + sgn * (18.0f + 6.0f * (f32)i), oy + 24.0f, ox + sgn * (16.0f + 6.0f * (f32)i), oy + 30.0f, 1.3f, 0.80f);
    }
    oy = 140.0f + dy + clampf(fh[13][11] * 1.2f, -4.0f, 4.0f);
    g_ellipse(120.0f, oy, 10.0f, 6.6f, 0.0f, 0.07f); g_ellipse(117.0f, oy - 2.6f, 3.2f, 1.6f, 0.0f, 0.75f);
    if (happy > 0.55f) { f32 m = (happy - 0.55f) * 22.0f; g_ellipse(120.0f, oy + 16.0f, 8.0f, 3.0f + m, 0.0f, 0.07f); g_ellipse(120.0f, oy + 17.5f + m * 0.45f, 5.0f, 1.6f + m * 0.4f, 0.0f, 0.60f); }
    else { g_arc(113.0f, oy + 9.0f, 7.0f, 0.03f, 0.47f, 2.4f, 0.07f); g_arc(127.0f, oy + 9.0f, 7.0f, 0.03f, 0.47f, 2.4f, 0.07f); }
}

/* ---- 4: the jellyfish choir -------------------------------------------------------------- */
#define TP 9
#define TL 5
static struct { f32 x, y, vy, ph, sq, tx[TL][TP], ty[TL][TP]; } jl[NVO];
static void jellies(void)
{
    static const f32 HX[NVO] = {52.0f, 142.0f, 208.0f, 108.0f, 196.0f, 66.0f};
    static const uint8_t ORD[NVO] = {0, 1, 2, 3, 4, 5};
    static f32 mx[46], my[46];
    static int first = 1;
    int i, j, k, n;
    f32 bg[8] = {-3.0f, -3.0f, 243.0f, -3.0f, 243.0f, 243.0f, -3.0f, 243.0f};
    voices();
    if (first) {
        for (i = 0; i < NVO; i++) { jl[i].x = HX[i]; jl[i].y = 158.0f - (vo[i].key - 36.0f) * 2.9f; for (j = 0; j < TL; j++) for (k = 0; k < TP; k++) { jl[i].tx[j][k] = jl[i].x + 6.0f * (f32)(j - 2); jl[i].ty[j][k] = jl[i].y + 13.0f * (f32)k; } }
        for (i = 0; i < 46; i++) { mx[i] = 240.0f * hs((uint32_t)i * 2u + 1u); my[i] = 240.0f * hs((uint32_t)i * 2u + 2u); }
        first = 0;
    }
    g_mode(G_MAX);
    g_fillv(bg, 4, 0.0f, 0.36f + 0.06f * all_lv, 240.0f, 0.09f);
    g_mode(G_ADD);
    for (i = 0; i < 5; i++) { f32 x = 20.0f + 52.0f * (f32)i + 12.0f * sin_turns(T * 0.03f + 0.3f * (f32)i); g_beam(x, -14.0f, x - 46.0f + 6.0f * sin_turns(T * 0.05f + (f32)i * 0.4f), 236.0f, 16.0f, 50.0f, 0.13f + 0.08f * all_lv, 0.0f, 1.0f); }
    for (n = 0; n < NVO; n++) {
        f32 r, cy, ph, sq, was, cx, lv, since;
        i = ORD[n]; lv = vo[i].lv; since = T - vo[i].at;
        r = 41.0f - (vo[i].key - 36.0f) * 0.62f; if (i == 5) r = 15.0f;
        ph = 0.16f + 0.34f * lv; jl[i].ph = fractf(jl[i].ph + DT * ph * exp2fx((vo[i].key - 48.0f) / 40.0f));
        was = jl[i].sq;
        sq = 0.5f - 0.5f * cos_turns(jl[i].ph < 0.35f ? jl[i].ph / 0.70f : 0.5f + (jl[i].ph - 0.35f) / 1.30f);              /* in quickly, out slowly, as they do */
        sq = sq * (0.45f + 0.55f * lv) + 0.9f * vo[i].vel * (since < 3.0f ? exp2fx(-since * 3.2f) * minf(1.0f, since * 12.0f) : 0.0f);
        jl[i].sq += (sq - jl[i].sq) * minf(1.0f, DT * 14.0f);
        jl[i].vy += -maxf(0.0f, jl[i].sq - was) * 60.0f + (158.0f - (vo[i].key - 36.0f) * 2.9f - jl[i].y + 7.0f * (1.0f - lv)) * 2.6f * DT - jl[i].vy * 1.9f * DT;
        jl[i].y += jl[i].vy * DT;
        jl[i].x += ((HX[i] + 11.0f * sin_turns(T * 0.045f + 0.37f * (f32)i) + (i == 5 ? 26.0f * sin_turns(T * 0.05f) : 0.0f)) - jl[i].x) * DT * 1.2f;
        for (k = 0; k < NVO; k++) if (k != i) {      /* they make room for each other */
            f32 dx = jl[i].x - jl[k].x, dy = jl[i].y - jl[k].y, d = sqrtfx(dx * dx + dy * dy) + 0.1f, need = r + (k == 5 ? 15.0f : 41.0f - (vo[k].key - 36.0f) * 0.62f);
            if (d < need) { jl[i].x += dx / d * (need - d) * DT * 2.4f; jl[i].y += dy / d * (need - d) * DT * 2.4f; }
        }
        cx = jl[i].x; cy = jl[i].y;
        {
            f32 W = r * (1.10f - 0.30f * jl[i].sq), H = r * (0.86f + 0.26f * jl[i].sq), a = 0.12f + 0.20f * lv, p[2 * 15], bell[2 * 15];
            for (j = 0; j < TL; j++) {           /* arms: they trail it, and a struck note's light runs down them */
                f32 ox = cx + W * 0.36f * (f32)(j - 2), oy = cy + H * 0.12f, seg = r * 0.36f;
                jl[i].tx[j][0] = ox; jl[i].ty[j][0] = oy;
                for (k = 1; k < TP; k++) {
                    f32 dx, dy, d, wx = 7.0f * sin_turns(T * 0.11f + 0.13f * (f32)k + 0.21f * (f32)i + 0.09f * (f32)j);
                    jl[i].tx[j][k] += wx * DT * 1.6f + (f32)(j - 2) * 1.0f * DT; jl[i].ty[j][k] += 17.0f * DT;
                    dx = jl[i].tx[j][k] - jl[i].tx[j][k - 1]; dy = jl[i].ty[j][k] - jl[i].ty[j][k - 1]; d = sqrtfx(dx * dx + dy * dy) + 0.01f;
                    jl[i].tx[j][k] = jl[i].tx[j][k - 1] + dx / d * seg; jl[i].ty[j][k] = jl[i].ty[j][k - 1] + dy / d * seg;
                }
                for (k = 1; k < TP; k++) {
                    f32 u = (f32)k / (f32)TP, run = since < 4.0f ? exp2fx(-(since * 0.75f - u) * (since * 0.75f - u) * 60.0f) * vo[i].vel : 0.0f;
                    g_line(jl[i].tx[j][k - 1], jl[i].ty[j][k - 1], jl[i].tx[j][k], jl[i].ty[j][k], (j & 1 ? 1.4f : 0.075f * r * (1.3f - u) + 1.0f), (0.13f + 0.14f * lv) * (1.0f - 0.75f * u) + 0.42f * run);
                    if (run > 0.15f) g_glow(jl[i].tx[j][k], jl[i].ty[j][k], 4.0f + 5.0f * run, 0.26f * run);
                }
            }
            g_glow(cx, cy - H * 0.2f, r * (1.6f + 0.5f * lv), 0.10f + 0.20f * lv);
            for (k = 0; k < 13; k++) { f32 t = 0.5f + (f32)k / 24.0f; bell[2 * k] = cx + W * cos_turns(t); bell[2 * k + 1] = cy + H * sin_turns(t); }
            bell[26] = cx + W * 0.72f; bell[27] = cy + H * 0.22f; bell[28] = cx - W * 0.72f; bell[29] = cy + H * 0.22f;
            g_fillv(bell, 15, cy - H, a + 0.24f, cy + H * 0.2f, a * 0.7f);
            for (k = 0; k < 15; k++) { p[2 * k] = cx + (bell[2 * k] - cx) * 0.62f; p[2 * k + 1] = cy - H * 0.05f + (bell[2 * k + 1] - cy) * 0.66f; }
            g_fillv(p, 15, cy - H, a * 0.9f, cy + H * 0.2f, a * 0.35f);
            for (k = 0; k < 5; k++) { f32 w = W * 0.4f; g_arc(cx + w * (f32)(k - 2), cy + H * 0.06f, w * 0.52f, 0.0f, 0.5f, 1.8f, 0.24f + 0.34f * lv); }
            g_poly(bell, 13, 0, 1.6f, 0.22f + 0.42f * lv);
            g_line(cx - W * 0.56f, cy - H * 0.52f, cx - W * 0.28f, cy - H * 0.80f, r * 0.10f, 0.35f);
            g_mode(G_PAINT);
            {
                f32 er = maxf(1.9f, r * 0.115f), ey = cy - H * 0.20f, o = lv < 0.06f ? 0.0f : 1.0f;
                for (k = -1; k <= 1; k += 2) {
                    f32 ex = cx + (f32)k * W * 0.30f;
                    if (o < 0.5f || lv > 0.62f) g_arc(ex, lv > 0.62f ? ey + er * 0.5f : ey - er * 0.4f, er * 1.1f, lv > 0.62f ? 0.54f : 0.04f, lv > 0.62f ? 0.96f : 0.46f, maxf(1.4f, er * 0.5f), 0.04f);
                    else { g_ellipse(ex, ey, er, er * 1.15f, 0.0f, 0.04f); g_disc(ex - er * 0.3f, ey - er * 0.4f, er * 0.36f, 1.0f); }
                    g_ellipse(ex + (f32)k * W * 0.17f, ey + er * 1.5f, er * 1.0f, er * 0.55f, 0.0f, 0.88f);
                }
                if (since < ev[vo[i].e < 0 ? 0 : vo[i].e].len && vo[i].e >= 0) g_ellipse(cx, ey + er * 1.7f, er * (0.5f + 0.4f * lv), er * (0.4f + 0.9f * lv), 0.0f, 0.04f);     /* singing */
                else g_arc(cx, ey + er * 0.9f, er * 0.8f, 0.05f, 0.45f, maxf(1.3f, er * 0.4f), 0.04f);
            }
            g_mode(G_ADD);
        }
    }
    for (i = 0; i < 46; i++) {                   /* specks in the water: pushed about by whoever swims by */
        f32 vx = 2.5f * sin_turns(T * 0.04f + hs((uint32_t)i)), vy = -2.0f - 4.0f * hs((uint32_t)i + 50u), g = 0.0f;
        for (k = 0; k < NVO; k++) { f32 dx = mx[i] - jl[k].x, dy = my[i] - jl[k].y, d2 = (dx * dx + dy * dy) / 1300.0f, f = exp2fx(-minf(d2, 20.0f)); vx += dx * f * (0.3f + 1.6f * jl[k].sq); vy += jl[k].vy * f * 1.4f; g = maxf(g, f * vo[k].lv); }
        mx[i] += vx * DT; my[i] += vy * DT;
        if (my[i] < -4.0f) my[i] += 248.0f;
        if (my[i] > 244.0f) my[i] -= 248.0f;
        mx[i] = clampf(mx[i], -4.0f, 244.0f);
        g_disc(mx[i], my[i], 0.8f + 0.9f * hs((uint32_t)i + 9u) + g, 0.20f + 0.55f * g);
    }
}

/* ---- 5: the sheep hills ------------------------------------------------------------------ */
#define NSH 9
static struct { f32 x, v, y, lean, hop, hv; int lay; } sh[NSH];
static f32 hill_ph[NVO], hill_a[NVO];
static f32 hill(int l, f32 x)                    /* the ridge of hill l: as many humps as its note is high, as steep as it is loud */
{
    static const f32 BASE[NVO] = {217.0f, 187.0f, 160.0f, 134.0f, 110.0f, 88.0f};
    f32 u = (x - 120.0f) / 240.0f, w = 0.75f + (vo[l].key - 36.0f) * 0.062f, a = 5.0f + 15.0f * hill_a[l];
    return BASE[l] - a * (sin_turns(fractf(u * w + hill_ph[l] + 8.0f)) + 0.28f * sin_turns(fractf(u * w * 2.0f - hill_ph[l] * 1.6f + 0.2f * (f32)l + 8.0f)));
}
static void sheep_draw(f32 x, f32 y, f32 r, f32 tip, int dir, f32 lv, int id)
{
    f32 c = cos_turns(fractf(tip + 1.0f)), s = sin_turns(fractf(tip + 1.0f)), d = (f32)dir, br = 1.0f + 0.03f * sin_turns(T * 0.2f + 0.17f * (f32)id);
    int k;
#define PX(a, b) (x + ((a) * c - (b) * s) * r)
#define PY(a, b) (y + ((a) * s + (b) * c) * r)
    for (k = 0; k < 4; k++) { f32 lx = -0.62f + 0.42f * (f32)k; g_line(PX(lx, -0.5f), PY(lx, -0.5f), PX(lx, 0.02f), PY(lx, 0.02f), r * 0.17f, 0.10f); }
    for (k = 0; k < 8; k++) { f32 a = (f32)k / 8.0f; g_disc(PX(0.74f * cos_turns(a), -0.98f * br + 0.40f * sin_turns(a)), PY(0.74f * cos_turns(a), -0.98f * br + 0.40f * sin_turns(a)), r * 0.40f, k > 0 && k < 4 ? 0.86f : 0.97f); }
    g_ellipse(PX(0.0f, -1.0f * br), PY(0.0f, -1.0f * br), r * 0.88f, r * 0.55f, 0.0f, 0.97f);
    g_ellipse(PX(d * 0.98f, -1.10f * br), PY(d * 0.98f, -1.10f * br), r * 0.36f, r * 0.44f, 0.0f, 0.13f);
    g_ellipse(PX(d * 0.62f, -1.24f * br), PY(d * 0.62f, -1.24f * br), r * 0.20f, r * 0.11f, 0.0f, 0.13f);
    g_ellipse(PX(d * 1.34f, -1.24f * br), PY(d * 1.34f, -1.24f * br), r * 0.20f, r * 0.11f, 0.0f, 0.13f);
    g_disc(PX(d * 0.92f, -1.50f * br), PY(d * 0.92f, -1.50f * br), r * 0.24f, 0.97f); g_disc(PX(d * 1.12f, -1.46f * br), PY(d * 1.12f, -1.46f * br), r * 0.18f, 0.97f);
    for (k = 0; k < 2; k++) {
        f32 e = d * (0.86f + 0.25f * (f32)k);
        if (lv > 0.05f) g_disc(PX(e, -1.12f * br), PY(e, -1.12f * br), maxf(1.0f, r * 0.10f), 1.0f);
        else g_line(PX(e - 0.08f, -1.10f * br), PY(e - 0.08f, -1.10f * br), PX(e + 0.08f, -1.10f * br), PY(e + 0.08f, -1.10f * br), 1.2f, 0.9f);
    }
}
static void hills(void)
{
    static const f32 TONE[NVO] = {0.17f, 0.27f, 0.37f, 0.47f, 0.57f, 0.67f};
    static const uint8_t LAY[NSH] = {0, 0, 0, 1, 1, 1, 2, 2, 3};
    static f32 sun_y = 96.0f, sun_v;
    static int first = 1;
    f32 bg[8] = {-3.0f, -3.0f, 243.0f, -3.0f, 243.0f, 130.0f, -3.0f, 130.0f};
    int i, k, l;
    voices();
    if (first) for (first = 0, i = 0; i < NSH; i++) { sh[i].lay = LAY[i]; sh[i].x = 26.0f + 188.0f * hs((uint32_t)i + 60u); }
    for (l = 0; l < NVO; l++) {
        f32 t = vo[l].lv + (T - vo[l].at < 2.0f ? 0.5f * vo[l].vel * exp2fx(-(T - vo[l].at) * 2.5f) : 0.0f);
        hill_a[l] += (t - hill_a[l]) * DT * (t > hill_a[l] ? 3.4f : 1.0f);
        hill_ph[l] = fractf(hill_ph[l] + DT * (0.012f + 0.045f * vo[l].lv) * (l & 1 ? -1.0f : 1.0f));
    }
    g_mode(G_MAX);
    g_fillv(bg, 4, 0.0f, 0.60f, 120.0f, 0.93f);
    g_mode(G_PAINT);
    for (i = 0; i < 3; i++) {                    /* cloud */
        f32 x = fractf(0.2f + 0.37f * (f32)i + T * (0.0035f + 0.002f * (f32)i)) * 320.0f - 40.0f, y = 17.0f + 15.0f * (f32)((i * 2) % 3);
        g_ellipse(x, y, 25.0f, 5.5f, 0.0f, 0.80f + 0.03f * (f32)i); g_disc(x - 7.0f, y - 4.0f, 7.0f, 0.80f + 0.03f * (f32)i); g_disc(x + 6.0f, y - 5.0f, 8.5f, 0.80f + 0.03f * (f32)i);
    }
    /* the sun is the melody: up with it, and down behind the hills when it has gone */
    spring_z(&sun_y, &sun_v, vo[5].lv > 0.05f ? 58.0f - (vo[5].key - 70.0f) * 3.2f : 106.0f, 1.9f, 0.9f, DT);
    {
        f32 x = 150.0f, y = sun_y, r = 25.0f, m = vo[5].lv;
        for (i = 0; i < 12; i++) { f32 a = fractf((f32)i / 12.0f + T * 0.01f), l0 = r + 5.0f, l1 = r + 8.0f + 13.0f * m + 2.0f * sin_turns(T * 0.3f + 0.25f * (f32)i); g_line(x + l0 * cos_turns(a), y + l0 * sin_turns(a), x + l1 * cos_turns(a), y + l1 * sin_turns(a), 3.6f, 1.0f); }
        g_disc(x, y, r, 1.0f);
        for (k = -1; k <= 1; k += 2) {
            if (m > 0.06f && m < 0.75f) { g_ellipse(x + 9.0f * (f32)k, y - 1.0f, 2.6f, 3.2f, 0.0f, 0.30f); } else g_arc(x + 9.0f * (f32)k, m > 0.06f ? y + 1.0f : y - 2.0f, 3.6f, m > 0.06f ? 0.54f : 0.04f, m > 0.06f ? 0.96f : 0.46f, 1.8f, 0.30f);
            g_ellipse(x + 15.0f * (f32)k, y + 5.0f, 3.6f, 2.2f, 0.0f, 0.70f);
        }
        g_arc(x, y + 3.0f, 4.6f, 0.04f, 0.46f, 1.9f, 0.30f);
    }
    for (l = NVO - 1; l >= 0; l--) {
        f32 lit = 0.10f * vo[l].lv;
        for (i = 0; i < 40; i++) {
            f32 x = 6.0f * (f32)i, y0 = hill(l, x), y1 = hill(l, x + 6.0f), q[8], top = 212.0f - 26.0f * (f32)l;
            q[0] = x - 0.5f; q[1] = y0; q[2] = x + 6.5f; q[3] = y1; q[4] = x + 6.5f; q[5] = 241.0f; q[6] = x - 0.5f; q[7] = 241.0f;
            g_fillv(q, 4, top, TONE[l] + 0.045f + lit, top + 46.0f, TONE[l] - 0.03f);
        }
        for (i = 0; i < 40; i++) g_line(6.0f * (f32)i, hill(l, 6.0f * (f32)i), 6.0f * (f32)i + 6.0f, hill(l, 6.0f * (f32)i + 6.0f), 1.6f, minf(1.0f, TONE[l] + 0.14f + 2.4f * lit));
        for (i = 0; i < 7; i++) {                /* flowers, that open as their hill sounds */
            f32 x = fractf(hs((uint32_t)(i + 10 * l) + 200u)) * 240.0f, y = hill(l, x) + 7.0f + 10.0f * hs((uint32_t)(i + 10 * l) + 300u), r = (0.6f + 2.3f * vo[l].lv) * (1.0f - 0.10f * (f32)l);
            if (l > 3) continue;
            for (k = 0; k < 5; k++) g_disc(x + r * 1.05f * cos_turns((f32)k * 0.2f), y + r * 1.05f * sin_turns((f32)k * 0.2f), r * 0.72f, TONE[l] + 0.30f + 0.12f * vo[l].lv);
            g_disc(x, y, r * 0.6f, 1.0f);
        }
        for (i = 0; i < NSH; i++) if (sh[i].lay == l) {
            f32 r = 12.5f - 2.2f * (f32)l, x = sh[i].x, slope = (hill(l, x + 5.0f) - hill(l, x - 5.0f)) * 0.1f, f = slope * 150.0f - sh[i].v * 1.3f, y;
            for (k = 0; k < NSH; k++) if (k != i && sh[k].lay == l) { f32 d = x - sh[k].x, w = 3.1f * r; if (absf(d) < w) f += (d >= 0.0f ? 1.0f : -1.0f) * (w - absf(d)) * 9.0f; }
            if (x < 20.0f) f += (20.0f - x) * 12.0f;
            if (x > 220.0f) f -= (x - 220.0f) * 12.0f;
            sh[i].v += f * DT; sh[i].x += sh[i].v * DT;
            sh[i].lean += (clampf(slope * 0.13f, -0.09f, 0.09f) - sh[i].lean) * DT * 7.0f;
            y = hill(l, sh[i].x);
            sheep_draw(sh[i].x, y + 1.5f, r, sh[i].lean, (i + (sh[i].x > 120.0f)) & 1 ? 1 : -1, all_lv, i);
        }
    }
}

/* ---- 6: bedtime -------------------------------------------------------------------------- */
/* A kitten under a patchwork quilt. The quilt is the map of harmony: a patch along is a fifth, a patch down a major
 * third, so the notes of a chord are always neighbours, and major and minor are different shapes. The map repeats, as a
 * quilt does, so a chord lights a pattern all over it. */
#define QX 8
#define QY 5
static f32 qh[QY + 1][QX + 1], qv[QY + 1][QX + 1], qg[QY][QX];
static void motif(int kind, f32 x, f32 y, f32 r, f32 a, f32 under)
{
    int k;
    switch (kind) {
    case 0: for (k = 0; k < 5; k++) { f32 u = 0.75f + 0.2f * (f32)k, p[6]; p[0] = x + r * cos_turns(fractf(u)); p[1] = y + r * sin_turns(fractf(u)); p[2] = x + r * 0.5f * cos_turns(fractf(u + 0.2f)); p[3] = y + r * 0.5f * sin_turns(fractf(u + 0.2f)); p[4] = x + r * 0.5f * cos_turns(fractf(u + 0.8f)); p[5] = y + r * 0.5f * sin_turns(fractf(u + 0.8f)); g_fill(p, 3, a); } g_disc(x, y, r * 0.45f, a); break;
    case 1: { f32 p[6]; g_disc(x - r * 0.42f, y - r * 0.25f, r * 0.50f, a); g_disc(x + r * 0.42f, y - r * 0.25f, r * 0.50f, a); p[0] = x - r * 0.88f; p[1] = y - r * 0.02f; p[2] = x + r * 0.88f; p[3] = y - r * 0.02f; p[4] = x; p[5] = y + r * 0.95f; g_fill(p, 3, a); break; }
    case 2: g_disc(x, y, r * 0.85f, a); g_disc(x + r * 0.42f, y - r * 0.22f, r * 0.70f, under); break;
    default: for (k = 0; k < 5; k++) g_disc(x + r * 0.55f * cos_turns((f32)k * 0.2f), y + r * 0.55f * sin_turns((f32)k * 0.2f), r * 0.36f, a); g_disc(x, y, r * 0.30f, under); break;
    }
}
static void quilt_at(int i, int j, f32 br, f32 *x, f32 *y)
{
    f32 u = (f32)i / (f32)QX - 0.5f, w = 1.0f + 0.05f * (f32)j, b = exp2fx(-u * u * 9.0f);
    *x = 120.0f + u * 250.0f * w; *y = 139.0f + 22.0f * (f32)j - b * (9.0f + 2.6f * br) * (1.0f - 0.10f * (f32)j) - qh[j][i] * 1.1f;
    if (j == QY) *y = maxf(*y, 244.0f);          /* (it hangs over the end of the bed) */
}
static void bedtime(void)
{
    static f32 sw[NVO], swv[NVO], cap, capv, lids, gzx, sleep_;
    int i, j, k, s;
    f32 br = sin_turns(T * 0.17f), hx, hy, op, x, y, lx;
    voices();
    for (s = 0; s < 2; s++) {                    /* the cloth: a note lifts it, and that rolls away under the patches */
        static f32 a[QY + 1][QX + 1];
        for (j = 0; j <= QY; j++) for (i = 0; i <= QX; i++) {
            f32 c = qh[j][i], l = i ? qh[j][i - 1] : c, r = i < QX ? qh[j][i + 1] : c, u = j ? qh[j - 1][i] : 0.0f, d = j < QY ? qh[j + 1][i] : c;
            a[j][i] = 42.0f * (l + r + u + d - 4.0f * c) - 6.0f * c - 1.7f * qv[j][i];
            for (k = 0; k < NVO; k++) if (T - vo[k].at < 0.15f && vo[k].at > 0.0f) { f32 dx = (f32)i - (key_x(vo[k].key) / 30.0f), dy = (f32)j - (k == 0 ? 4.0f : k == 5 ? 1.0f : 2.5f); a[j][i] += (60.0f + 330.0f * vo[k].vel * vo[k].vel) * exp2fx(-(dx * dx + dy * dy) * 0.8f); }
        }
        for (j = 0; j <= QY; j++) for (i = 0; i <= QX; i++) { qv[j][i] += a[j][i] * DT * 0.5f; qh[j][i] += qv[j][i] * DT * 0.5f; }
    }
    g_mode(G_MAX);
    { f32 bg[8] = {-3.0f, -3.0f, 243.0f, -3.0f, 243.0f, 160.0f, -3.0f, 160.0f}; g_fillv(bg, 4, 0.0f, 0.10f, 150.0f, 0.25f); }
    for (i = 0; i < 26; i++) { x = 9.0f + 37.0f * (f32)(i % 7) + (i / 7 & 1 ? 18.0f : 0.0f); y = 12.0f + 30.0f * (f32)(i / 7); g_disc(x, y, 1.1f, 0.24f + 0.06f * sin_turns(T * 0.2f + hs((uint32_t)i))); }
    g_glow(120.0f, 84.0f, 130.0f, 0.12f + 0.16f * all_lv);
    /* the mobile over the bed: a charm for each voice, on a string that is shorter the higher it is */
    g_mode(G_PAINT);
    for (k = 0; k < NVO; k++) {
        static const f32 MX[NVO] = {20.0f, 48.0f, 76.0f, 170.0f, 196.0f, 222.0f};
        f32 lv = vo[k].lv, len = 62.0f - (vo[k].key - 36.0f) * 0.95f;
        if (T - vo[k].at < DT) swv[k] += (k & 1 ? -1.0f : 1.0f) * (0.12f + 0.38f * vo[k].vel);
        swv[k] += (-(9.0f + 260.0f / len) * sw[k] - 0.5f * swv[k]) * DT; sw[k] += swv[k] * DT;
        x = MX[k] + len * sin_turns(fractf(sw[k] + 1.0f)); y = -2.0f + len * cos_turns(fractf(sw[k] + 1.0f));
        g_line(MX[k], -2.0f, x, y, 1.1f, 0.42f);
        g_mode(G_MAX); g_glow(x, y + 7.0f, 13.0f + 17.0f * lv, 0.12f + 0.62f * lv); g_mode(G_PAINT);
        motif(k == 0 ? 2 : k == 5 ? 0 : k & 1 ? 0 : 1, x, y + 7.0f, 8.5f + 2.2f * lv, minf(1.0f, 0.62f + 0.6f * lv), 0.20f + 0.45f * lv);
    }
    /* a headboard, a pillow, and who is on it */
    g_ellipse(120.0f, 122.0f, 112.0f, 62.0f, 0.0f, 0.30f); g_ellipse(120.0f, 124.0f, 104.0f, 56.0f, 0.0f, 0.24f);
    g_ellipse(120.0f, 117.0f, 88.0f, 33.0f, 0.0f, 0.78f); g_ellipse(120.0f, 114.0f, 85.0f, 30.0f, 0.0f, 0.90f);
    g_ellipse(120.0f, 122.0f, 50.0f, 24.0f, 0.0f, 0.80f);
    lx = vo[5].e >= 0 ? clampf((key_x(vo[5].key) - 150.0f) / 50.0f, -1.0f, 1.0f) : 0.0f;
    sleep_ += ((all_lv < 0.06f ? 1.0f : 0.0f) - sleep_) * DT * (all_lv < 0.06f ? 0.9f : 3.0f);
    gzx += (lx * (1.0f - sleep_) - gzx) * DT * 3.0f;
    op = all_lv < 0.05f ? 0.0f : 0.36f + 0.42f * all_lv + 0.30f * exp2fx(-(T - vo[5].at) * 2.5f) * vo[5].vel;
    if (fractf(T * 0.21f) < 0.035f) op = 0.0f;
    lids += (op - lids) * DT * (op > lids ? 5.0f : op == 0.0f && all_lv > 0.05f ? 14.0f : 1.4f);
    hx = 120.0f + gzx * 4.0f; hy = 98.0f - 1.4f * br - 1.5f * all_lv + 2.5f * sleep_;
    for (k = -1; k <= 1; k += 2) {               /* ears */
        f32 q[6], g = (f32)k, tw = k > 0 ? 3.0f * exp2fx(-(T - vo[5].at) * 6.0f) * vo[5].vel : 0.0f;
        q[0] = hx + g * 41.0f; q[1] = hy - 6.0f; q[2] = hx + g * 17.0f; q[3] = hy - 29.0f; q[4] = hx + g * (40.0f + tw); q[5] = hy - 45.0f + tw; g_fill(q, 3, 0.60f);
        q[0] = hx + g * 37.0f; q[1] = hy - 14.0f; q[2] = hx + g * 24.0f; q[3] = hy - 27.0f; q[4] = hx + g * (37.5f + tw); q[5] = hy - 37.0f + tw; g_fill(q, 3, 0.76f);
    }
    /* the nightcap: its end hangs, and swings with the tune */
    if (T - vo[5].at < DT) capv += clampf((vo[5].kv) * 0.02f, -0.5f, 0.5f) + (vo[5].vel * 0.35f) * (lx >= 0.0f ? 1.0f : -1.0f);
    capv += (-15.0f * cap - 1.1f * capv) * DT; cap += capv * DT;
    {
        f32 px = hx + 1.0f, py = hy - 29.0f, a = 0.76f, w = 25.0f;
        for (k = 0; k < 13; k++) {
            f32 u = (f32)k / 12.0f;
            g_disc(px, py, w * (1.0f - 0.80f * u), (k / 2) & 1 ? 0.46f : 0.34f);
            a += 0.075f + (k > 4 ? cap * 0.10f : cap * 0.02f); if (a > 1.27f + cap * 0.5f) a = 1.27f + cap * 0.5f;
            px += (11.2f - 1.2f * u) * cos_turns(fractf(a)); py += (6.4f - 0.4f * u) * sin_turns(fractf(a));
        }
        g_disc(px, py, 8.0f, 0.97f); g_disc(px - 2.0f, py - 2.0f, 3.6f, 1.0f);
    }
    g_ellipse(hx, hy, 43.0f, 34.0f, 0.0f, 0.60f);
    for (k = 0; k < 9; k++) { f32 u = ((f32)k - 4.0f) / 4.0f; g_disc(hx + 27.0f * u, hy - 27.0f + 7.0f * u * u, 6.2f, k & 1 ? 0.92f : 0.98f); }
    for (k = -1; k <= 1; k += 2) for (i = 0; i < 2; i++) g_line(hx + (f32)k * 41.0f, hy + 1.0f + 8.0f * (f32)i, hx + (f32)k * 33.0f, hy + 2.0f + 6.5f * (f32)i, 3.2f, 0.47f);      /* a tabby */
    g_ellipse(hx, hy + 14.0f, 19.0f, 12.5f, 0.0f, 0.88f);
    for (k = -1; k <= 1; k += 2) { sleepy_eye(hx + (f32)k * 18.0f, hy + 1.0f, 8.2f, clampf(lids, 0.0f, 1.0f), gzx, -0.3f, 0.60f, 0.06f); g_ellipse(hx + (f32)k * 28.0f, hy + 13.0f, 6.0f, 3.6f, 0.0f, 0.74f); }
    { f32 q[6]; q[0] = hx - 3.6f; q[1] = hy + 8.0f; q[2] = hx + 3.6f; q[3] = hy + 8.0f; q[4] = hx; q[5] = hy + 11.6f; g_fill(q, 3, 0.45f); }
    if (lids > 0.72f) g_ellipse(hx, hy + 17.0f, 3.2f, 3.6f, 0.0f, 0.12f);
    else { g_arc(hx - 4.0f, hy + 12.4f, 4.0f, 0.03f, 0.47f, 1.7f, 0.12f); g_arc(hx + 4.0f, hy + 12.4f, 4.0f, 0.03f, 0.47f, 1.7f, 0.12f); }
    /* the quilt */
    for (j = 0; j < QY; j++) for (i = 0; i < QX; i++) {
        int pc = (i * 7 + j * 4 + 5) % 12;
        f32 q[8], cx, cy, g = 0.0f, tone, d = absf((f32)i - 3.5f) + (f32)j, tilt, w;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == pc) g = maxf(g, minf(1.0f, vo[k].lv * 1.35f) * smooth01((T - vo[k].at - 0.05f * d) * 5.0f));       /* it spreads from her outwards */
        qg[j][i] += (g - qg[j][i]) * DT * (g > qg[j][i] ? 9.0f : 2.2f); g = qg[j][i];
        quilt_at(i, j, br, &q[0], &q[1]); quilt_at(i + 1, j, br, &q[2], &q[3]); quilt_at(i + 1, j + 1, br, &q[4], &q[5]); quilt_at(i, j + 1, br, &q[6], &q[7]);
        cx = (q[0] + q[2] + q[4] + q[6]) * 0.25f; cy = (q[1] + q[3] + q[5] + q[7]) * 0.25f;
        tilt = clampf((qh[j + 1][i] - qh[j][i]) * 0.022f + (qh[j][i + 1] - qh[j][i]) * 0.014f, -0.09f, 0.09f);
        tone = clampf(((i + j) & 1 ? 0.33f : 0.42f) + 0.03f * (f32)(pc % 3) + tilt + g * 0.40f, 0.1f, 0.95f);
        g_fill(q, 4, tone);
        w = 7.6f + 1.8f * g;
        motif(pc % 4, cx, cy, w, clampf(tone + 0.13f + 0.12f * g, 0.0f, 1.0f), tone);
    }
    for (j = 0; j <= QY; j++) for (i = 0; i <= QX; i++) {                /* its stitching */
        f32 x1, y1, x2, y2;
        quilt_at(i, j, br, &x1, &y1);
        for (s = 0; s < 2; s++) {
            if (s ? j == QY : i == QX) continue;
            quilt_at(s ? i : i + 1, s ? j + 1 : j, br, &x2, &y2);
            for (k = 0; k < 4; k++) { f32 u = ((f32)k + 0.2f) * 0.25f, v = u + 0.15f; g_line(lerpf(x1, x2, u), lerpf(y1, y2, u), lerpf(x1, x2, v), lerpf(y1, y2, v), 1.5f, 0.74f); }
        }
    }
    for (i = 0; i < 2 * QX; i++) {               /* the sheet turned down over it, and two paws */
        f32 x1, y1, x2, y2; quilt_at(i / 2, 0, br, &x1, &y1); quilt_at(i / 2 + 1, 0, br, &x2, &y2);
        x = lerpf(x1, x2, (f32)(i & 1) * 0.5f + 0.25f); y = lerpf(y1, y2, (f32)(i & 1) * 0.5f + 0.25f);
        g_ellipse(x, y + 1.0f, 10.5f, 8.0f, 0.0f, 0.84f); g_ellipse(x, y - 1.6f, 10.5f, 6.4f, 0.0f, 0.95f);
    }
    for (k = -1; k <= 1; k += 2) {
        f32 q1, q2; quilt_at(4 + k, 0, br, &q1, &q2); x = 120.0f + (f32)k * 25.0f;
        g_ellipse(x, q2 - 2.0f, 10.5f, 8.4f, 0.0f, 0.60f); g_ellipse(x, q2 + 1.0f, 8.0f, 5.4f, 0.0f, 0.88f);
        g_line(x - 2.8f, q2 + 1.0f, x - 2.8f, q2 + 5.0f, 1.2f, 0.50f); g_line(x + 2.8f, q2 + 1.0f, x + 2.8f, q2 + 5.0f, 1.2f, 0.50f);
    }
    if (sleep_ > 0.6f) for (k = 0; k < 3; k++) { f32 u = fractf(T * 0.16f + 0.33f * (f32)k), z = (2.0f + 5.0f * u) * minf(1.0f, (1.0f - u) * 4.0f) * minf(1.0f, (sleep_ - 0.6f) * 4.0f), p[8]; x = hx - 48.0f - 22.0f * u + 4.0f * sin_turns(u); y = hy - 22.0f - 50.0f * u; p[0] = x - z; p[1] = y - z; p[2] = x + z; p[3] = y - z; p[4] = x - z; p[5] = y + z; p[6] = x + z; p[7] = y + z; if (z > 0.8f) g_poly(p, 4, 0, maxf(1.4f, z * 0.4f), 0.92f); }
}

/* somebody small, seen from the front: who 0 cat 1 bunny 2 bear 3 mouse 4 fox 5 owl. base: the floor. up 0 lying .. 1 dancing */
static void critter(f32 x, f32 base, f32 r, int who, f32 fur, f32 up, f32 sway, f32 lx, f32 ly, int singing, int awake)
{
    f32 hy2 = base - r * (0.85f + 1.05f * up), hx2 = x + sway * r * 0.35f, pale = minf(1.0f, fur + 0.24f);
    int k;
    g_ellipse(x + sway * r * 0.1f, base - r * (0.42f + 0.25f * up), r * (0.86f - 0.12f * up), r * (0.45f + 0.35f * up), 0.0f, fur - 0.05f);
    g_ellipse(x + sway * r * 0.1f, base - r * (0.36f + 0.22f * up), r * 0.48f, r * (0.28f + 0.30f * up), 0.0f, pale);
    for (k = -1; k <= 1; k += 2) {
        f32 g = (f32)k, ey = hy2 - r * 0.62f;
        if (up > 0.3f) g_line(x + g * r * 0.55f, base - r * 0.95f * up, x + g * r * (1.10f + 0.1f * sway * g), base - r * (0.75f + (0.75f + 0.5f * g * sway) * up), r * 0.30f, fur);      /* arms, waved in turn */
        g_ellipse(x + g * r * 0.42f, base - r * 0.10f, r * 0.30f, r * 0.17f, 0.0f, pale);
        switch (who) {
        case 0: case 4: { f32 q[6], h = who ? 1.42f : 1.25f; q[0] = hx2 + g * r * 0.94f; q[1] = hy2 - r * 0.25f; q[2] = hx2 + g * r * 0.22f; q[3] = hy2 - r * 0.72f; q[4] = hx2 + g * r * 0.86f; q[5] = hy2 - r * h; g_fill(q, 3, fur); break; }
        case 1: g_line(hx2 + g * r * 0.40f, ey, hx2 + g * r * (0.62f + 0.55f * (1.0f - up)) + sway * r * 0.3f, hy2 - r * (0.75f + 1.15f * up), r * 0.42f, fur); g_line(hx2 + g * r * 0.40f, ey, hx2 + g * r * (0.62f + 0.55f * (1.0f - up)) + sway * r * 0.3f, hy2 - r * (0.75f + 1.05f * up), r * 0.17f, pale); break;
        case 2: g_disc(hx2 + g * r * 0.72f, hy2 - r * 0.62f, r * 0.34f, fur); g_disc(hx2 + g * r * 0.72f, hy2 - r * 0.62f, r * 0.17f, pale); break;
        case 3: g_disc(hx2 + g * r * 0.86f, hy2 - r * 0.62f, r * 0.52f, fur); g_disc(hx2 + g * r * 0.86f, hy2 - r * 0.62f, r * 0.32f, pale); break;
        default: { f32 q[6]; q[0] = hx2 + g * r * 0.85f; q[1] = hy2 - r * 0.45f; q[2] = hx2 + g * r * 0.15f; q[3] = hy2 - r * 0.70f; q[4] = hx2 + g * r * 0.72f; q[5] = hy2 - r * 1.12f; g_fill(q, 3, fur); break; }
        }
    }
    g_ellipse(hx2, hy2, r, r * 0.84f, 0.0f, fur);
    if (who == 5) for (k = -1; k <= 1; k += 2) g_disc(hx2 + (f32)k * r * 0.40f, hy2 - r * 0.02f, r * 0.42f, pale);
    else g_ellipse(hx2, hy2 + r * 0.36f, r * 0.46f, r * 0.32f, 0.0f, pale);
    for (k = -1; k <= 1; k += 2) {
        sleepy_eye(hx2 + (f32)k * r * 0.42f, hy2 - r * 0.02f, maxf(1.5f, r * 0.17f), awake ? 1.0f : 0.0f, lx, ly, fur, 0.05f);
        g_ellipse(hx2 + (f32)k * r * 0.70f, hy2 + r * 0.32f, r * 0.17f, r * 0.10f, 0.0f, minf(1.0f, fur + 0.14f));
    }
    g_ellipse(hx2, hy2 + r * 0.20f, r * 0.13f, r * 0.09f, 0.0f, who == 5 ? 0.85f : 0.08f);
    if (singing) g_ellipse(hx2, hy2 + r * 0.48f, r * 0.14f, r * 0.17f, 0.0f, 0.08f);
    else g_arc(hx2, hy2 + r * 0.30f, r * 0.16f, 0.05f, 0.45f, 1.2f, 0.08f);
}

/* ---- 7: the little house ----------------------------------------------------------------- */
/* Twelve rooms, one a note: a room along is a fifth, a floor down a major third, and four by three is all twelve once.
 * So a chord is rooms next door to each other, and going from chord to chord is lights going on along a landing. */
#define HC 4
#define HR 3
static struct { f32 lit, up, uv, dy, dv, lamp, lampv, turn; } rm[HR][HC];
static void house(void)
{
    static const uint8_t WHO[HR][HC] = {{0, 1, 5, 3}, {2, 4, 1, 0}, {3, 2, 0, 1}};
    static const f32 FUR[HR][HC] = {{0.66f, 0.80f, 0.56f, 0.70f}, {0.58f, 0.68f, 0.72f, 0.80f}, {0.62f, 0.72f, 0.58f, 0.66f}};
    static f32 fx = 120.0f, fy = 20.0f, fvx, fvy, tx[14], ty[14];
    static int tn_;
    int i, j, k, c;
    f32 px, py;
    voices();
    for (j = 0; j < HR; j++) for (i = 0; i < HC; i++) {
        int pc = (i * 7 + j * 4) % 12;
        f32 g = 0.0f, nb = 0.0f;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == pc) {
            g = maxf(g, minf(1.0f, vo[k].lv * 1.3f));
            if (T - vo[k].at < DT * 0.99f) { rm[j][i].dv += (k == 0 ? 60.0f : 26.0f) * vo[k].vel; rm[j][i].uv += 2.5f + 5.0f * vo[k].vel; rm[j][i].lampv += (pc & 1 ? 1.0f : -1.0f) * (0.2f + 0.9f * vo[k].vel); }
        }
        rm[j][i].lit += (g - rm[j][i].lit) * DT * (g > rm[j][i].lit ? 11.0f : 1.7f);
        spring_z(&rm[j][i].up, &rm[j][i].uv, g > 0.05f ? 0.45f + 0.55f * g : rm[j][i].lit > 0.12f ? 0.35f : 0.0f, 9.0f, 0.45f, DT);
        if (i) nb += rm[j][i - 1].dy - rm[j][i].dy;
        if (i < HC - 1) nb += rm[j][i + 1].dy - rm[j][i].dy;
        if (j) nb += rm[j - 1][i].dy - rm[j][i].dy;
        if (j < HR - 1) nb += rm[j + 1][i].dy - rm[j][i].dy;
        rm[j][i].dv += (nb * 60.0f - rm[j][i].dy * 90.0f - rm[j][i].dv * 5.0f) * DT; rm[j][i].dy += rm[j][i].dv * DT;     /* (the floors give, and next door feels it) */
        rm[j][i].lampv += (-30.0f * rm[j][i].lamp - 0.9f * rm[j][i].lampv) * DT; rm[j][i].lamp += rm[j][i].lampv * DT;
        rm[j][i].turn = fractf(rm[j][i].turn + DT * rm[j][i].lit * 0.55f);
    }
    if (vo[5].e >= 0 && vo[5].lv > 0.05f) {      /* the melody is a firefly, off to whichever room its note is */
        int pc = ev[vo[5].e].key % 12;
        for (j = 0; j < HR; j++) for (i = 0; i < HC; i++) if ((i * 7 + j * 4) % 12 == pc) { px = 30.0f + 60.0f * (f32)i + (i & 1 ? 13.0f : -13.0f); py = 34.0f + 74.0f * (f32)j; spring_z(&fx, &fvx, px + 6.0f * sin_turns(T * 0.5f), 5.5f, 0.75f, DT); spring_z(&fy, &fvy, py + 5.0f * sin_turns(T * 0.8f), 5.5f, 0.75f, DT); }
    } else { spring_z(&fx, &fvx, 196.0f + 6.0f * sin_turns(T * 0.1f), 1.5f, 0.9f, DT); spring_z(&fy, &fvy, 8.0f, 1.5f, 0.9f, DT); }
    tn_ = (tn_ + 1) % 14; tx[tn_] = fx; ty[tn_] = fy;
    g_mode(G_PAINT);
    g_rect(-2.0f, -2.0f, 244.0f, 244.0f, 0.17f);
    for (j = 0; j < HR; j++) for (i = 0; i < HC; i++) {
        f32 x0 = 2.0f + 60.0f * (f32)i, y0 = 20.0f + 74.0f * (f32)j + rm[j][i].dy, W = 56.0f, H = 70.0f, l = rm[j][i].lit, wall = 0.085f + 0.45f * l, cx = x0 + 28.0f, fl = y0 + H - 7.0f, up = clampf(rm[j][i].up, 0.0f, 1.25f), dim = 0.42f + 0.58f * minf(1.0f, l * 1.6f), a, b, side = i & 1 ? -1.0f : 1.0f, sx = cx - side * 17.0f, ph;
        int pat = (i + 2 * j) % 4, prop = (i * 5 + j * 7) % 6;
        g_rect(x0, y0, W, H, wall);
        for (k = 0; k < 5; k++) {                /* wallpaper */
            f32 t = wall + 0.030f + 0.07f * l;
            if (pat == 0) g_rect(x0 + 3.0f + 11.0f * (f32)k, y0, 5.0f, H - 7.0f, t);
            else if (pat == 1) for (c = 0; c < 4; c++) g_disc(x0 + 6.0f + 11.0f * (f32)k, y0 + 8.0f + 15.0f * (f32)c + (k & 1 ? 7.0f : 0.0f), 1.7f, t + 0.03f);
            else if (pat == 2) g_rect(x0, y0 + 4.0f + 13.0f * (f32)k, W, 1.6f, t);
        }
        g_rect(x0, y0 + H - 7.0f, W, 7.0f, 0.13f + 0.30f * l); g_rect(x0, y0 + H - 7.0f, W, 1.4f, 0.22f + 0.45f * l);
        a = 0.12f + 0.42f * l;                   /* what each one keeps by them, and it joins in */
        switch (prop) {
        case 0: b = 9.0f + 13.0f * up; g_line(sx, fl - 8.0f, sx + 2.0f * sin_turns(T * 0.2f), fl - 8.0f - b, 1.8f, a + 0.16f); for (k = 0; k < 4; k++) g_ellipse(sx + (k & 1 ? 4.5f : -4.5f), fl - 11.0f - b * 0.27f * (f32)k, 4.6f, 2.2f, 0.0f, a + 0.16f); motif(3, sx + 2.0f * sin_turns(T * 0.2f), fl - 9.0f - b, 2.0f + 4.4f * l, 0.30f + 0.68f * l, a); g_rect(sx - 5.0f, fl - 9.0f, 10.0f, 9.0f, a + 0.08f); break;      /* a plant: it flowers */
        case 1: g_rect(sx - 9.0f, fl - 13.0f, 18.0f, 13.0f, a + 0.05f); g_ellipse(sx, fl - 14.0f, 9.0f, 3.4f, 0.0f, 0.06f); g_ellipse(sx, fl - 14.0f, 3.0f, 1.3f, 0.0f, a + 0.30f); g_disc(sx + 6.0f * cos_turns(rm[j][i].turn), fl - 14.0f + 2.2f * sin_turns(rm[j][i].turn), 1.0f, a + 0.4f); g_line(sx + side * 9.0f, fl - 22.0f, sx + side * 3.0f, fl - 15.0f, 1.4f, a + 0.3f); break;            /* a record, going round */
        case 2: g_rect(sx - 9.5f, y0 + 17.0f, 19.0f, 22.0f, a + 0.22f); g_rect(sx - 7.5f, y0 + 19.0f, 15.0f, 18.0f, 0.07f); g_disc(sx + 2.0f, y0 + 25.0f, 3.6f, 0.80f); g_disc(sx + 3.8f, y0 + 24.0f, 3.0f, 0.07f); g_rect(sx - 0.7f, y0 + 18.0f, 1.4f, 20.0f, a + 0.22f); break;           /* a window */
        case 3: for (k = 0; k < 3; k++) { g_rect(sx - 10.0f, fl - 11.0f - 12.0f * (f32)k, 20.0f, 2.0f, a + 0.2f); for (c = 0; c < 4; c++) g_rect(sx - 9.0f + 4.4f * (f32)c, fl - 19.5f - 12.0f * (f32)k + 3.0f * hs((uint32_t)(c + 9 * k + 31 * i)), 3.6f, 8.6f, a + 0.05f + 0.26f * hs((uint32_t)(c * 3 + k + 7 * j))); } break;      /* books */
        case 4: g_rect(sx - 10.0f, fl - 11.0f, 20.0f, 2.4f, a + 0.2f); g_rect(sx - 8.0f, fl - 9.0f, 2.0f, 9.0f, a + 0.1f); g_rect(sx + 6.0f, fl - 9.0f, 2.0f, 9.0f, a + 0.1f); g_ellipse(sx, fl - 16.0f, 6.0f, 5.0f, 0.0f, a + 0.36f); g_line(sx + 5.0f, fl - 16.0f, sx + 9.0f, fl - 20.0f, 2.2f, a + 0.36f); for (k = 0; k < 3; k++) { f32 u = fractf(T * 0.35f + 0.33f * (f32)k); if (l > 0.12f) g_disc(sx + 9.0f + 3.0f * sin_turns(u + 0.2f * (f32)k), fl - 23.0f - 19.0f * u, (1.0f + 2.6f * u) * (1.0f - u) * 2.0f * l, wall + 0.24f); } break;                      /* tea */
        default: ph = 2.0f * sin_turns(T * 0.17f + 0.3f * (f32)i); g_line(sx, fl - 2.0f, sx + ph, fl - 22.0f - 15.0f * up, 1.0f, a + 0.3f); g_ellipse(sx + ph, fl - 29.0f - 15.0f * up, 6.8f, 8.0f, 0.0f, 0.20f + 0.50f * l); g_disc(sx + ph - 2.2f, fl - 32.0f - 15.0f * up, 1.6f, 0.30f + 0.68f * l); break;       /* a balloon */
        }
        px = cx + 17.0f * sin_turns(fractf(rm[j][i].lamp * 0.16f + 1.0f)); py = y0 + 13.0f * cos_turns(fractf(rm[j][i].lamp * 0.16f + 1.0f));
        if (l > 0.03f) { g_mode(G_ADD); g_glow(px, py + 5.0f, 38.0f, 0.28f * l); g_mode(G_PAINT); }
        g_line(cx, y0, px, py, 1.2f, a + 0.2f); g_disc(px, py + 3.0f, 3.6f, 0.26f + 0.74f * l);
        {
            f32 d = sqrtfx((fx - cx) * (fx - cx) + (fy - fl + 24.0f) * (fy - fl + 24.0f)) + 1.0f, sway = l > 0.05f ? sin_turns(T * (0.45f + 0.03f * (f32)((i * 7 + j * 4) % 12)) + 0.2f * (f32)i) * minf(1.0f, l * 1.6f) : 0.0f; int fresh = 0;
            for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == (i * 7 + j * 4) % 12 && T - vo[k].at < minf(0.7f, ev[vo[k].e].len)) fresh = 1;
            critter(cx + side * 9.0f, fl + 2.0f, 11.5f, WHO[j][i], FUR[j][i] * dim, up, sway, (fx - cx) / d, (fy - fl + 24.0f) / d, fresh, l > 0.10f);
            if (l < 0.05f && all_lv < 0.05f && T > 1.0f && (i + j) % 2 == 0) { f32 u = fractf(T * 0.22f + 0.13f * (f32)(i + 5 * j)), z = (1.2f + 2.2f * u) * minf(1.0f, (1.0f - u) * 4.0f), q[8], zx = cx + side * 9.0f + 8.0f + 5.0f * u, zy = fl - 20.0f - 16.0f * u; q[0] = zx - z; q[1] = zy - z; q[2] = zx + z; q[3] = zy - z; q[4] = zx - z; q[5] = zy + z; q[6] = zx + z; q[7] = zy + z; g_poly(q, 4, 0, 1.2f, 0.62f); }
        }
    }
    g_rect(-2.0f, -2.0f, 244.0f, 14.0f, 0.05f);  /* the sky, and a roof of scalloped tiles */
    for (i = 0; i < 9; i++) g_disc(12.0f + 27.0f * (f32)i, 3.0f + 5.0f * hs((uint32_t)i), 0.9f, 0.5f + 0.2f * sin_turns(T * 0.3f + hs((uint32_t)i)));
    for (i = 0; i < 17; i++) { g_disc(15.0f * (f32)i, 13.0f, 7.8f, i & 1 ? 0.30f : 0.35f); }
    g_rect(-2.0f, 13.0f, 244.0f, 5.0f, 0.24f);
    for (k = 1; k < 14; k++) { int a1 = (tn_ + 1 + k) % 14; g_disc(tx[a1], ty[a1], 0.5f + 0.13f * (f32)k, 0.55f + 0.03f * (f32)k); }
    g_mode(G_ADD); g_glow(fx, fy, 11.0f + 6.0f * vo[5].lv, 0.40f + 0.20f * vo[5].lv); g_mode(G_PAINT);
    g_disc(fx, fy, 3.0f, 1.0f);
}

/* ---- 8: the otter raft ------------------------------------------------------------------- */
#define NW 62
static f32 wh[NW], wv[NW];
static void water(f32 c, f32 loss)               /* one line of water, struck where the notes are */
{
    int i, k, q;
    for (q = 0; q < 3; q++) {
        f32 a[NW], dt = DT / 3.0f;
        for (i = 0; i < NW; i++) {
            a[i] = c * ((i ? wh[i - 1] : wh[0]) + (i < NW - 1 ? wh[i + 1] : wh[NW - 1]) - 2.0f * wh[i]) - 3.0f * wh[i] - loss * wv[i];
            for (k = 0; k < NVO; k++) if (vo[k].at > 0.0f && T - vo[k].at < 0.12f) { f32 d = (f32)i * 4.0f - 2.0f - key_x(vo[k].key); a[i] -= (120.0f + 760.0f * vo[k].vel * vo[k].vel) * exp2fx(-d * d / 190.0f); }
        }
        for (i = 0; i < NW; i++) { wv[i] += a[i] * dt; wh[i] += wv[i] * dt; }
    }
}
static f32 wat(f32 x) { f32 k = clampf((x + 2.0f) * 0.25f, 0.0f, (f32)NW - 1.01f); int i = (int)k; return lerpf(wh[i], wh[i + 1], k - (f32)i); }
static f32 swell(f32 x, int row) { return (2.2f + 0.8f * (f32)row) * sin_turns(x / 170.0f - T * 0.09f + 0.31f * (f32)row) + 1.2f * sin_turns(x / 71.0f + T * 0.13f + 0.2f * (f32)row); }
static void otter(f32 x, f32 y, f32 r, f32 tip, f32 fur, f32 lv, f32 since, f32 lx, int vi, int cub)
{
    f32 ca = cos_turns(fractf(tip + 1.0f)), sa = sin_turns(fractf(tip + 1.0f));
    int k, sing = since < 0.8f && lv > 0.05f;
#define OX(a, b) (x + ((a) * ca - (b) * sa) * r)
#define OY(a, b) (y + ((a) * sa + (b) * ca) * r)
    static const f32 B[7][2] = {{-0.55f, 0.62f}, {-0.1f, 0.72f}, {0.4f, 0.74f}, {0.9f, 0.68f}, {1.35f, 0.54f}, {1.75f, 0.36f}, {2.1f, 0.22f}};
    for (k = 6; k >= 0; k--) g_disc(OX(B[k][0], 0.12f), OY(B[k][0], 0.12f), B[k][1] * r, fur);
    for (k = 1; k < 5; k++) g_ellipse(OX(B[k][0], -0.10f), OY(B[k][0], -0.10f), B[k][1] * r * 0.80f, B[k][1] * r * 0.62f, 0.0f, fur + 0.13f);          /* a tummy, up */
    for (k = 0; k < 2; k++) { f32 w = 0.10f * sin_turns(T * 0.35f + 0.5f * (f32)k + 0.2f * (f32)vi) * (0.4f + lv); g_ellipse(OX(1.62f + 0.40f * (f32)k, -0.42f + w), OY(1.62f + 0.40f * (f32)k, -0.42f + w), r * 0.20f, r * 0.30f, 0.0f, fur - 0.07f); }       /* feet */
    for (k = -1; k <= 1; k += 2) g_disc(OX(-1.02f + 0.62f * (f32)k, -0.86f), OY(-1.02f + 0.62f * (f32)k, -0.86f), r * 0.20f, fur - 0.05f);
    g_ellipse(OX(-1.02f, -0.36f), OY(-1.02f, -0.36f), r * 0.82f, r * 0.72f, 0.0f, fur + 0.05f);
    g_ellipse(OX(-1.02f, -0.12f), OY(-1.02f, -0.12f), r * 0.50f, r * 0.36f, 0.0f, fur + 0.26f);
    for (k = -1; k <= 1; k += 2) {
        sleepy_eye(OX(-1.02f + 0.38f * (f32)k, -0.46f), OY(-1.02f + 0.38f * (f32)k, -0.46f), maxf(1.6f, r * 0.125f), lv > 0.07f ? 1.0f : 0.0f, lx, -0.8f, fur + 0.05f, 0.03f);
        g_ellipse(OX(-1.02f + 0.62f * (f32)k, -0.18f), OY(-1.02f + 0.62f * (f32)k, -0.18f), r * 0.13f, r * 0.08f, 0.0f, 0.75f);
        g_line(OX(-1.02f + 0.40f * (f32)k, -0.08f), OY(-1.02f + 0.40f * (f32)k, -0.08f), OX(-1.02f + 0.92f * (f32)k, -0.14f), OY(-1.02f + 0.92f * (f32)k, -0.14f), 0.9f, 0.96f);
    }
    g_ellipse(OX(-1.02f, -0.26f), OY(-1.02f, -0.26f), r * 0.15f, r * 0.11f, 0.0f, 0.03f);
    if (sing) g_ellipse(OX(-1.02f, 0.02f), OY(-1.02f, 0.02f), r * 0.12f, r * 0.15f, 0.0f, 0.05f); else g_arc(OX(-1.02f, -0.10f), OY(-1.02f, -0.10f), r * 0.14f, 0.05f, 0.45f, 1.2f, 0.05f);
    if (!cub) {                                  /* a shell on the tummy: it is what sounds */
        f32 hop = since < 1.0f ? 0.5f * vo[vi].vel * sin_turns(minf(since * 1.2f, 0.5f)) : 0.0f;
        motif(vi == 0 ? 2 : vi & 1 ? 0 : 1, OX(0.35f, -0.78f - hop), OY(0.35f, -0.78f - hop), r * (0.30f + 0.12f * lv), 0.84f + 0.16f * lv, fur + 0.13f);
        for (k = -1; k <= 1; k += 2) g_disc(OX(0.35f + 0.42f * (f32)k, -0.55f), OY(0.35f + 0.42f * (f32)k, -0.55f), r * 0.17f, fur - 0.05f);
    }
}
static void otters(void)
{
    static const f32 OXX[5] = {128.0f, 48.0f, 196.0f, 92.0f, 206.0f}, OYY[5] = {207.0f, 211.0f, 176.0f, 174.0f, 150.0f}, OR[5] = {21.0f, 20.0f, 15.5f, 15.0f, 11.0f};
    static const uint8_t BACK[5] = {4, 3, 2, 1, 0};
    static f32 act[NVO];
    static f32 bx[16], by[16], bl[16];
    static int bn;
    int i, j, k, row;
    f32 q[8], look;
    voices(); water(520.0f, 0.75f);
    look = clampf((key_x(vo[5].key) - 150.0f) / 50.0f, -1.0f, 1.0f);
    { f32 b[8] = {-3.0f, -3.0f, 243.0f, -3.0f, 243.0f, 140.0f, -3.0f, 140.0f}; g_mode(G_MAX); g_fillv(b, 4, 0.0f, 0.05f, 136.0f, 0.23f + 0.05f * all_lv); }
    for (i = 0; i < 44; i++) { f32 x = 240.0f * hs((uint32_t)i * 3u + 1u), y = 128.0f * hs((uint32_t)i * 3u + 2u); g_disc(x, y, 0.7f + 0.5f * hs((uint32_t)i), 0.30f + 0.14f * sin_turns(T * (0.1f + 0.2f * hs((uint32_t)i + 7u)) + hs((uint32_t)i))); }
    /* the aurora: a curtain for each note, hung where it is on the keys, higher for a higher one. A chord is its folds */
    g_mode(G_MAX);
    for (i = 0; i < NVO; i++) {
        act[i] += (vo[i].lv - act[i]) * DT * (vo[i].lv > act[i] ? 3.0f : 0.8f);
        if (act[i] < 0.02f) continue;
        for (j = 0; j < 15; j++) {
            f32 u = ((f32)j - 7.0f) / 7.0f, x = key_x(vo[i].key) + u * (34.0f + 14.0f * act[i]) + 9.0f * sin_turns(T * 0.06f + 0.55f * u + 0.21f * (f32)i), foot = 122.0f - (vo[i].key - 36.0f) * 1.05f + 9.0f * sin_turns(0.8f * u + T * 0.08f + 0.37f * (f32)i), w = 1.0f - u * u, ph = 0.72f + 0.28f * sin_turns(T * 0.35f + 0.9f * u + 0.3f * (f32)i);
            g_beam(x, foot, x + 5.0f, foot - 48.0f - 50.0f * act[i], 13.0f, 10.0f, minf(0.46f, (0.16f + 0.75f * act[i]) * minf(1.0f, act[i] * 6.0f) * (0.35f + 0.65f * w) * ph), 0.0f, 1.0f);
            g_beam(x, foot, x - 0.6f, foot + 8.0f, 8.0f, 3.0f, minf(0.42f, (0.14f + 0.6f * act[i]) * minf(1.0f, act[i] * 6.0f) * w * ph), 0.0f, 1.0f);
        }
    }
    g_mode(G_PAINT);
    g_ellipse(38.0f, 137.0f, 62.0f, 13.0f, 0.0f, 0.10f); g_ellipse(205.0f, 138.0f, 70.0f, 10.0f, 0.0f, 0.10f);      /* islands */
    for (row = 0; row < 4; row++) {              /* the sea, in four swells, with somebody lying on three of them */
        static const f32 RY[4] = {136.0f, 156.0f, 183.0f, 217.0f}, TN[4] = {0.27f, 0.23f, 0.19f, 0.15f};
        f32 amp = 0.35f + 0.25f * (f32)row;
        for (i = 0; i < 5; i++) {
            f32 since, x, y, tip;
            j = BACK[i];
            if ((row == 1 && j == 4) || (row == 2 && (j == 2 || j == 3)) || (row == 3 && j < 2)) {
                x = OXX[j] + 5.0f * sin_turns(T * 0.035f + 0.3f * (f32)j); y = OYY[j] + swell(x, row) + wat(x) * amp;
                tip = clampf((swell(x + 14.0f, row) - swell(x - 14.0f, row) + (wat(x + 14.0f) - wat(x - 14.0f)) * amp) * 0.005f, -0.05f, 0.05f);
                since = T - vo[j].at;
                if (j < 2 || j == 2 || j == 3) if (j & 1) { int o = j - 1; f32 x2 = OXX[o] + 5.0f * sin_turns(T * 0.035f + 0.3f * (f32)o); g_line(x + OR[j] * 1.7f, y - OR[j] * 0.2f, x2 - OR[o] * 1.2f, OYY[o] + swell(x2, row) + wat(x2) * amp + OR[o] * 0.1f, OR[j] * 0.34f, 0.60f); }       /* paw in paw, so as not to drift apart */
                otter(x, y, OR[j], tip, 0.61f + 0.03f * (f32)(j % 3), vo[j].lv, since, look, j, 0);
                if (j == 0) {                    /* the cub, on a tummy: the melody */
                    f32 up = vo[5].lv, cy = y - 24.0f - 3.0f * up - (T - vo[5].at < 0.6f ? 7.0f * vo[5].vel * sin_turns((T - vo[5].at) / 1.2f) : 0.0f);
                    critter(x + 19.0f, cy + 12.0f, 10.5f, 2, 0.72f, 0.55f * minf(1.0f, up * 2.0f), 0.5f * sin_turns(T * 0.4f) * up, look, -0.7f, T - vo[5].at < 0.5f && up > 0.05f, up > 0.05f);
                    if (T - vo[5].at < DT * 0.99f) { bx[bn % 16] = x + 19.0f; by[bn % 16] = cy - 12.0f; bl[bn++ % 16] = vo[5].vel; }
                }
            }
        }
        for (i = 0; i < 40; i++) {
            f32 x = 6.0f * (f32)i, y0 = RY[row] + swell(x, row) + wat(x) * amp, y1 = RY[row] + swell(x + 6.0f, row) + wat(x + 6.0f) * amp, near_ = row == 0 ? 0.0f : 0.02f;
            q[0] = x - 0.5f; q[1] = y0; q[2] = x + 6.5f; q[3] = y1; q[4] = x + 6.5f; q[5] = 242.0f; q[6] = x - 0.5f; q[7] = 242.0f;
            g_fill(q, 4, TN[row] - near_);
            g_line(x, y0, x + 6.0f, y1, 1.8f, minf(0.45f, TN[row] + 0.12f + clampf(-(wat(x) * 0.03f), 0.0f, 0.3f)));
        }
        for (i = 0; i < NVO; i++) for (k = 0; k < 4; k++) {               /* the aurora again, in the water */
            f32 x = key_x(vo[i].key) + 26.0f * (hs((uint32_t)(k + 5 * i + 37 * row)) - 0.5f) + 5.0f * sin_turns(T * 0.12f + 0.3f * (f32)k), y = RY[row] + 6.0f + 4.6f * (f32)k + swell(x, row) + wat(x) * amp, w = (3.0f + 9.0f * hs((uint32_t)(k * 7 + i))) * act[i];
            if (w > 0.7f) g_line(x - w, y, x + w, y, 1.7f, minf(0.45f, TN[row] + 0.08f + 0.34f * act[i]));
        }
    }
    for (i = 0; i < 16; i++) if (bl[i] > 0.0f) { /* what the cub sings goes up to the sky, a star each */
        by[i] -= (17.0f + 24.0f * bl[i]) * DT; bx[i] += 9.0f * sin_turns(T * 0.23f + 0.3f * (f32)i) * DT; bl[i] -= DT * 0.13f;
        if (bl[i] > 0.0f) { g_mode(G_MAX); g_glow(bx[i], by[i], 13.0f, 0.45f * minf(1.0f, bl[i] * 2.0f)); g_mode(G_PAINT); motif(0, bx[i], by[i], 2.0f + 4.0f * minf(1.0f, bl[i] * 1.5f), 1.0f, 0.0f); }
    }
}

/* ---- 9: the bubble bath ------------------------------------------------------------------ */
#define NBB 18
static struct { f32 x, y, vx, vy, r, want, wob, pop; int e, vi; } bb[NBB];
static void bath(void)
{
    static f32 foam, hat, hatv, gzx, open_, sleep_, dk[3] = {34.0f, 196.0f, 220.0f}, dkv[3];
    int i, j, k;
    f32 hx3 = 120.0f, hy3, op, q[8], br = sin_turns(T * 0.18f);
    voices(); water(700.0f, 0.95f);
    for (k = 0; k < NVO; k++) if (T - vo[k].at < DT * 0.99f) {               /* a note is a bubble, from the water where its key is: low ones big */
        int b = 0;
        for (i = 0; i < NBB; i++) if (bb[i].r <= 0.0f && bb[i].pop <= 0.0f) { b = i; break; } else if (bb[i].y < bb[b].y) b = i;
        bb[b].x = clampf(key_x(vo[k].key) + (key_x(vo[k].key) > 84.0f && key_x(vo[k].key) < 156.0f ? (vo[k].key > 60.0f ? 44.0f : -44.0f) : 0.0f), 14.0f, 226.0f); bb[b].y = 150.0f; bb[b].vx = 0.0f; bb[b].vy = -34.0f - 60.0f * vo[k].vel; bb[b].r = 3.0f; bb[b].want = (27.0f - (vo[k].key - 36.0f) * 0.42f) * (0.62f + 0.38f * vo[k].vel); bb[b].wob = 0.6f + 0.6f * vo[k].vel; bb[b].pop = 0.0f; bb[b].e = vo[k].e; bb[b].vi = k;
        hatv += (k == 5 ? 3.0f : 1.2f) * vo[k].vel;
    }
    for (i = 0; i < NBB; i++) if (bb[i].r > 0.0f) {
        f32 l = loud(bb[i].e, T), home = 128.0f - ((f32)ev[bb[i].e].key - 36.0f) * 2.1f, age = T - ev[bb[i].e].t;
        int held = age < ev[bb[i].e].len;
        bb[i].r += (bb[i].want * (0.72f + 0.28f * minf(1.0f, l * 1.4f)) - bb[i].r) * DT * 6.0f;
        bb[i].vy += ((held ? (home - bb[i].y) * 2.2f : -26.0f) - bb[i].vy * 1.6f) * DT; bb[i].vx += (6.0f * sin_turns(T * 0.09f + 0.17f * (f32)i) - bb[i].vx * 1.3f) * DT;
        for (j = 0; j < NBB; j++) if (j != i && bb[j].r > 0.0f) { f32 dx = bb[i].x - bb[j].x, dy = bb[i].y - bb[j].y, d = sqrtfx(dx * dx + dy * dy) + 0.1f, need = (bb[i].r + bb[j].r) * 0.96f; if (d < need) { bb[i].vx += dx / d * (need - d) * 26.0f * DT; bb[i].vy += dy / d * (need - d) * 26.0f * DT; bb[i].wob = maxf(bb[i].wob, 0.25f); } }
        { f32 dx = bb[i].x - 120.0f, dy = bb[i].y - 100.0f, d = sqrtfx(dx * dx + dy * dy) + 0.1f, need = bb[i].r + 43.0f; if (d < need) { bb[i].vx += dx / d * (need - d) * 34.0f * DT; bb[i].vy += dy / d * (need - d) * 12.0f * DT; } }
        if (bb[i].x < bb[i].r) bb[i].vx += (bb[i].r - bb[i].x) * 40.0f * DT;
        if (bb[i].x > 240.0f - bb[i].r) bb[i].vx -= (bb[i].x - 240.0f + bb[i].r) * 40.0f * DT;
        bb[i].x += bb[i].vx * DT; bb[i].y += bb[i].vy * DT; bb[i].wob *= exp2fx(-DT * 1.6f);
        if ((!held && age > ev[bb[i].e].len + 0.5f + 0.9f * hs((uint32_t)bb[i].e)) || bb[i].y < 10.0f) { bb[i].pop = 0.34f; bb[i].want = bb[i].r; bb[i].r = 0.0f; }
    } else if (bb[i].pop > 0.0f) bb[i].pop -= DT;
    foam += (all_lv - foam) * DT * (all_lv > foam ? 1.6f : 0.35f);
    spring_z(&hat, &hatv, foam, 11.0f, 0.28f, DT);
    g_mode(G_PAINT);
    g_rect(-2.0f, -2.0f, 244.0f, 200.0f, 0.24f);
    for (j = 0; j < 6; j++) for (i = 0; i < 8; i++) {                        /* tiles: a note's ring of light goes out over them */
        f32 x = 15.0f + 30.0f * (f32)i, y = 13.0f + 27.0f * (f32)j, g = 0.0f;
        for (k = 0; k < NVO; k++) if (vo[k].at > 0.0f && T - vo[k].at < 2.2f) { f32 dx = x - key_x(vo[k].key), dy = y - 150.0f, d = sqrtfx(dx * dx + dy * dy) - (T - vo[k].at) * 135.0f; g += 0.24f * vo[k].vel * exp2fx(-d * d / 420.0f) * (1.0f - (T - vo[k].at) / 2.2f); }
        g_rect(x - 14.0f, y - 12.5f, 28.0f, 25.0f, minf(0.465f, 0.30f + 0.025f * (f32)((i * 3 + j * 5) % 3) + 0.05f * all_lv + g));
        if ((i + 2 * j) % 5 == 0) motif((i + j) % 4, x, y, 5.5f, minf(0.8f, 0.38f + g), 0.31f + g);
    }
    /* who is in it */
    sleep_ += ((all_lv < 0.06f ? 1.0f : 0.0f) - sleep_) * DT * (all_lv < 0.06f ? 0.9f : 3.0f);
    gzx += (clampf((key_x(vo[5].key) - 150.0f) / 45.0f, -1.0f, 1.0f) * (1.0f - sleep_) - gzx) * DT * 3.0f;
    op = all_lv < 0.05f || fractf(T * 0.19f) < 0.03f ? 0.0f : 0.80f + 0.4f * vo[5].lv;
    open_ += (op - open_) * DT * (op > open_ ? 7.0f : all_lv > 0.05f ? 16.0f : 1.6f);
    hx3 += gzx * 4.0f; hy3 = 106.0f - 1.5f * br + 0.35f * wat(120.0f) + 3.0f * sleep_ - 2.0f * all_lv;
    g_ellipse(120.0f, 160.0f, 45.0f, 34.0f, 0.0f, 0.56f);
    for (k = -1; k <= 1; k += 2) { g_disc(hx3 + (f32)k * 30.0f, hy3 - 25.0f, 12.0f, 0.58f); g_disc(hx3 + (f32)k * 30.0f, hy3 - 25.0f, 6.6f, 0.74f); }
    g_ellipse(hx3, hy3, 40.0f, 34.0f, 0.0f, 0.60f);
    g_ellipse(hx3, hy3 + 13.0f, 18.0f, 13.0f, 0.0f, 0.86f);
    for (k = -1; k <= 1; k += 2) { sleepy_eye(hx3 + (f32)k * 17.5f, hy3 - 1.0f, 6.2f, clampf(open_, 0.0f, 1.0f), gzx, -0.5f, 0.60f, 0.06f); g_ellipse(hx3 + (f32)k * 27.0f, hy3 + 11.0f, 6.4f, 4.0f, 0.0f, 0.72f); }
    g_ellipse(hx3, hy3 + 7.0f, 6.0f, 4.2f, 0.0f, 0.09f); g_ellipse(hx3 - 1.8f, hy3 + 5.4f, 1.8f, 1.0f, 0.0f, 0.8f);
    if (vo[5].lv > 0.35f || all_lv > 0.75f) { f32 m = maxf(vo[5].lv, all_lv - 0.2f); g_ellipse(hx3, hy3 + 18.0f, 4.6f, 1.5f + 4.0f * m, 0.0f, 0.09f); g_ellipse(hx3, hy3 + 19.0f + 1.8f * m, 2.8f, 0.8f + 1.6f * m, 0.0f, 0.66f); }
    else g_arc(hx3, hy3 + 12.0f, 5.6f, 0.05f, 0.45f, 2.0f, 0.09f);
    {                                            /* a hat of foam: the more there is going on, the taller */
        f32 h = clampf(hat, 0.0f, 1.3f);
        for (j = 0; j < 4; j++) { f32 w = 27.0f - 6.4f * (f32)j, y = hy3 - 28.0f - (4.0f + 11.0f * h) * (f32)j, lx2 = (f32)(j * j) * hatv * 0.35f; for (i = -2; i <= 2; i++) g_disc(hx3 + lx2 + w * 0.42f * (f32)i, y + 1.6f * (f32)(i * i) * (1.0f - 0.2f * (f32)j), 9.4f - 1.5f * (f32)j + 1.0f * (f32)((i + j) & 1), i == 2 || (i == 1 && (j & 1)) ? 0.88f : 0.97f); }
    }
    /* the water, the ducks on it, and toes */
    for (i = 0; i < 40; i++) { f32 x = 6.0f * (f32)i, y0 = 151.0f + 1.5f * sin_turns(x / 80.0f - T * 0.15f) + wat(x) * 0.8f, y1 = 151.0f + 1.5f * sin_turns((x + 6.0f) / 80.0f - T * 0.15f) + wat(x + 6.0f) * 0.8f; q[0] = x - 0.5f; q[1] = y0; q[2] = x + 6.5f; q[3] = y1; q[4] = x + 6.5f; q[5] = 200.0f; q[6] = x - 0.5f; q[7] = 200.0f; g_fill(q, 4, 0.43f); g_line(x, y0, x + 6.0f, y1, 2.2f, 0.80f); }
    for (k = -1; k <= 1; k += 2) {
        f32 x = 120.0f + (f32)k * 62.0f, y = 158.0f + 0.4f * wat(x), wig = vo[0].lv * sin_turns(T * 1.1f + (k > 0 ? 0.5f : 0.0f));
        for (i = 0; i < 4; i++) g_disc(x + ((f32)i - 1.5f) * 6.4f * (f32)k, y - 14.0f + 1.6f * absf((f32)i - 0.8f) - 2.4f * wig * (f32)(i & 1 ? 1 : -1), 4.2f - 0.4f * (f32)i, 0.66f);
        g_ellipse(x, y - 3.0f, 14.0f, 12.0f, 0.0f, 0.60f); g_ellipse(x, y - 2.0f, 8.0f, 7.0f, 0.0f, 0.76f);
    }
    for (i = 0; i < 3; i++) {                    /* ducks: they slide down every wave that goes by */
        f32 r = i ? 7.6f : 11.0f, x, y, sl, d = i ? -1.0f : 1.0f, f;
        sl = (wat(dk[i] + 6.0f) - wat(dk[i] - 6.0f)) / 12.0f; f = sl * 260.0f - dkv[i] * 1.1f + ((i == 0 ? 30.0f : i == 1 ? 201.0f : 224.0f) - dk[i]) * 1.4f;
        dkv[i] += f * DT; dk[i] = clampf(dk[i] + dkv[i] * DT, 10.0f, 230.0f); x = dk[i]; y = 151.0f + wat(x) * 0.8f; sl = clampf(sl, -0.6f, 0.6f);
        g_ellipse(x, y - r * 0.35f, r * 1.15f, r * 0.72f, 0.0f, 0.90f); { f32 p[6]; p[0] = x - d * r * 0.8f; p[1] = y - r * 0.5f; p[2] = x - d * r * 1.55f; p[3] = y - r * (1.0f - d * sl * 0.6f); p[4] = x - d * r * 0.5f; p[5] = y; g_fill(p, 3, 0.90f); }
        g_ellipse(x - d * r * 0.15f, y - r * 0.35f, r * 0.55f, r * 0.34f, 0.0f, 0.82f);
        g_disc(x + d * r * 0.62f, y - r * (1.28f - d * sl * 0.4f), r * 0.62f, 0.93f); g_disc(x + d * r * 0.78f, y - r * (1.40f - d * sl * 0.4f), maxf(1.2f, r * 0.12f), 0.06f);
        g_ellipse(x + d * r * 1.28f, y - r * (1.16f - d * sl * 0.4f), r * 0.32f, r * 0.17f, 0.0f, 0.62f);
    }
    g_rect(-2.0f, 172.0f, 244.0f, 10.0f, 0.93f);
    for (i = 0; i < 25; i++) { f32 x = 10.0f * (f32)i, n = hs((uint32_t)i + 400u), r = 5.0f + 5.0f * n + (3.0f + 9.0f * hs((uint32_t)i + 410u)) * foam; g_disc(x + 3.0f * n, 176.0f + clampf(0.6f * wat(x), -9.0f, 4.0f) - r * 0.35f, r, i % 3 ? 0.97f : 0.90f); }     /* foam along the edge */
    g_rect(-2.0f, 178.0f, 244.0f, 64.0f, 0.86f); /* the tub */
    g_rect(-2.0f, 176.0f, 244.0f, 11.0f, 0.97f); g_rect(-2.0f, 187.0f, 244.0f, 2.6f, 0.70f);
    for (i = 0; i < 8; i++) motif(i & 1 ? 1 : 0, 15.0f + 30.0f * (f32)i, 212.0f + (i & 1 ? 5.0f : -3.0f), 7.0f + 2.5f * vo[i % NVO].lv, 0.72f - 0.16f * vo[i % NVO].lv, 0.86f);
    g_rect(-2.0f, 233.0f, 244.0f, 9.0f, 0.74f);
    for (k = -1; k <= 1; k += 2) { g_ellipse(120.0f + (f32)k * 33.0f, 177.0f, 11.0f, 9.0f, 0.0f, 0.60f); for (i = -1; i <= 1; i++) g_ellipse(120.0f + (f32)k * 33.0f + 5.6f * (f32)i, 182.0f, 3.2f, 3.8f, 0.0f, 0.66f); }           /* paws on the rim */
    for (i = 0; i < NBB; i++) {                  /* the bubbles, in front of everything: clear, with a lit rim */
        f32 l, x = bb[i].x, y = bb[i].y, rx, ry, w;
        if (bb[i].pop > 0.0f) { f32 u = 1.0f - bb[i].pop / 0.34f; for (k = 0; k < 8; k++) { f32 a = (f32)k * 0.125f, d = bb[i].want * (1.0f + 0.45f * u); g_disc(x + d * cos_turns(a), y + d * sin_turns(a), 1.9f * (1.0f - u), 0.97f); } continue; }
        if (bb[i].r < 1.0f) continue;
        l = minf(1.0f, loud(bb[i].e, T) * 1.4f); w = bb[i].wob * 0.16f * sin_turns(T * 2.1f + 0.2f * (f32)i); rx = bb[i].r * (1.0f + w); ry = bb[i].r * (1.0f - w);
        g_mode(G_ADD); g_ellipse(x, y, rx, ry, 0.0f, 0.05f + 0.13f * l); g_glow(x - rx * 0.2f, y + ry * 0.35f, bb[i].r * 0.8f, 0.10f + 0.22f * l); g_mode(G_PAINT);
        motif(bb[i].vi == 5 ? 0 : bb[i].vi & 1 ? 1 : 3, x, y + ry * 0.05f, bb[i].r * (0.22f + 0.16f * l), 0.70f + 0.28f * l, 0.45f);
        g_mode(G_MAX); g_ellipse(x, y, rx, ry, 1.7f, 0.74f + 0.24f * l); g_arc(x, y, bb[i].r * 0.74f, 0.55f, 0.70f, maxf(1.6f, bb[i].r * 0.12f), 1.0f); g_disc(x + rx * 0.45f, y + ry * 0.48f, maxf(1.0f, bb[i].r * 0.08f), 0.95f); g_mode(G_PAINT);
    }
}

/* ==== the unicorns: drawn for one ink ====================================================== */
static f32 sn(f32 t) { return sin_turns(fractf(t + 64.0f)); }
static f32 cs(f32 t) { return cos_turns(fractf(t + 64.0f)); }
/* a small one from the side. x, y: the middle of its body; d: 1 facing right, -1 left; gait: turns of its canter;
 * go: how much it canters, 0..1; skin: how light; lit: its horn */
static void unicorn(f32 x, f32 y, f32 r, f32 d, f32 tip, f32 gait, f32 go, f32 skin, f32 lit, int awake)
{
    f32 c = cs(tip) * r, s = sn(tip) * r, dark = skin * 0.62f, nod = 0.10f * go * sn(gait + 0.15f), q[8];
    int k;
#define UX(a, b) (x + ((a) * c - (b) * s) * d)
#define UY(a, b) (y + (a) * s + (b) * c)
    for (k = 0; k < 9; k++) {                    /* tail */
        f32 u = (f32)k / 8.0f, w = 0.14f * go * sn(gait - u * 0.6f) * u, a = -0.85f - 0.95f * u, b = -0.30f - 0.35f * sn(u * 0.5f) + (0.85f - 0.55f * go) * u * u + w;
        g_disc(UX(a, b), UY(a, b), r * (0.17f + 0.17f * sn(u * 0.5f)), k & 1 ? dark : dark * 0.75f);
    }
    for (k = 0; k < 4; k++) {                    /* legs: the far pair first */
        f32 ph = gait + (k & 1 ? 0.5f : 0.0f) + (k > 1 ? 0.12f : 0.0f), hx = k & 1 ? 0.55f : -0.58f, sw = 0.36f * go * sn(ph), up = 0.26f * go * maxf(0.0f, cs(ph)), t = k < 2 ? dark : skin;
        hx += k < 2 ? 0.14f : -0.05f;
        g_line(UX(hx, 0.30f), UY(hx, 0.30f), UX(hx + sw * 0.7f, 0.74f - up * 0.4f), UY(hx + sw * 0.7f, 0.74f - up * 0.4f), r * 0.34f, t);
        g_line(UX(hx + sw * 0.7f, 0.74f - up * 0.4f), UY(hx + sw * 0.7f, 0.74f - up * 0.4f), UX(hx + sw * 1.2f - up * 0.5f, 1.12f - up), UY(hx + sw * 1.2f - up * 0.5f, 1.12f - up), r * 0.30f, t);
        g_disc(UX(hx + sw * 1.2f - up * 0.5f, 1.14f - up), UY(hx + sw * 1.2f - up * 0.5f, 1.14f - up), r * 0.17f, dark * 0.7f);
    }
    for (k = 0; k < 5; k++) g_disc(UX(-0.52f + 0.26f * (f32)k, 0.02f), UY(-0.52f + 0.26f * (f32)k, 0.02f), r * (k == 2 ? 0.52f : 0.55f), skin);
    g_line(UX(0.55f, -0.15f), UY(0.55f, -0.15f), UX(0.92f, -0.95f + nod), UY(0.92f, -0.95f + nod), r * 0.66f, skin);
    q[0] = UX(1.12f, -1.66f + nod); q[1] = UY(1.12f, -1.66f + nod); q[2] = UX(1.42f, -1.58f + nod); q[3] = UY(1.42f, -1.58f + nod); q[4] = UX(1.72f, -2.55f + nod); q[5] = UY(1.72f, -2.55f + nod);
    g_fill(q, 3, 0.55f + 0.45f * lit);
    for (k = 0; k < 3; k++) { f32 u = 0.2f + 0.24f * (f32)k, w = 0.17f * (1.0f - u); g_line(UX(1.27f + 0.45f * u - w, -1.62f - 0.93f * u + nod), UY(1.27f + 0.45f * u - w, -1.62f - 0.93f * u + nod), UX(1.27f + 0.45f * u + w, -1.70f - 0.93f * u + nod), UY(1.27f + 0.45f * u + w, -1.70f - 0.93f * u + nod), maxf(1.0f, r * 0.05f), 0.25f); }
    g_disc(UX(1.10f, -1.18f + nod), UY(1.10f, -1.18f + nod), r * 0.58f, skin);
    g_line(UX(1.20f, -1.05f + nod), UY(1.20f, -1.05f + nod), UX(1.58f, -0.94f + nod), UY(1.58f, -0.94f + nod), r * 0.60f, skin);
    q[0] = UX(0.72f, -1.52f + nod); q[1] = UY(0.72f, -1.52f + nod); q[2] = UX(1.05f, -1.68f + nod); q[3] = UY(1.05f, -1.68f + nod); q[4] = UX(0.76f, -2.12f + nod); q[5] = UY(0.76f, -2.12f + nod);
    g_fill(q, 3, skin);
    for (k = 0; k < 7; k++) {                    /* mane, and a curl over the brow */
        f32 u = (f32)k / 6.0f, a = 0.86f - 0.62f * u - 0.10f * go * u, b = -1.62f + 1.35f * u + 0.06f * sn(gait + u) + nod * (1.0f - u);
        g_disc(UX(a, b), UY(a, b), r * (0.27f - 0.06f * u), k & 1 ? dark : dark * 0.75f);
    }
    g_disc(UX(1.10f, -1.64f + nod), UY(1.10f, -1.64f + nod), r * 0.20f, dark);
    if (awake) { g_ellipse(UX(1.22f, -1.16f + nod), UY(1.22f, -1.16f + nod), r * 0.13f, r * 0.17f, 0.0f, 0.0f); g_disc(UX(1.25f, -1.22f + nod), UY(1.25f, -1.22f + nod), maxf(0.7f, r * 0.055f), 1.0f); }
    else g_arc(UX(1.22f, -1.20f + nod), UY(1.22f, -1.20f + nod), r * 0.15f, 0.04f, 0.46f, maxf(1.1f, r * 0.07f), 0.0f);
    g_ellipse(UX(1.18f, -0.90f + nod), UY(1.18f, -0.90f + nod), r * 0.15f, r * 0.09f, 0.0f, skin * 0.78f);
    g_disc(UX(1.72f, -1.00f + nod), UY(1.72f, -1.00f + nod), maxf(0.6f, r * 0.045f), dark * 0.5f);
#undef UX
#undef UY
}
static struct { f32 x, y, vx, vy, a, r; } sp[24];
static int spn;
static void spark(f32 x, f32 y, f32 vx, f32 vy, f32 r) { int i = spn++ % 24; sp[i].x = x; sp[i].y = y; sp[i].vx = vx; sp[i].vy = vy; sp[i].a = 1.0f; sp[i].r = r; }
static void sparks(void)
{
    int i;
    for (i = 0; i < 24; i++) if (sp[i].a > 0.0f) {
        sp[i].x += sp[i].vx * DT; sp[i].y += sp[i].vy * DT; sp[i].vx *= 1.0f - 0.7f * DT; sp[i].vy *= 1.0f - 0.7f * DT; sp[i].a -= DT * 0.42f;
        if (sp[i].a <= 0.0f) continue;
        g_mode(G_MAX); g_glow(sp[i].x, sp[i].y, sp[i].r * 3.0f, 0.5f * sp[i].a); motif(0, sp[i].x, sp[i].y, sp[i].r * (0.4f + 0.6f * sp[i].a), minf(1.0f, sp[i].a * 1.6f), 0.0f);
    }
}

/* ---- 10: the mane ------------------------------------------------------------------------ */
#define K0_ 34
#define NK 46
static void mane(void)
{
    static f32 e[NK], hit[NK], lids, horn_, nod, nodv, look_;
    int i, k, n;
    f32 br = sn(T * 0.15f), hx = 88.0f, hy = 122.0f + 1.6f * br, q[8], wind = 0.35f + 0.65f * all_lv;
    voices();
    /* it nods to the bass, and lifts its head to a high tune */
    if (vo[0].at > 0.0f && T - vo[0].at < DT * 0.99f) nodv += 16.0f + 26.0f * vo[0].vel;
    nodv += (-22.0f * nod - 5.0f * nodv) * DT; nod += nodv * DT;
    look_ += ((vo[5].lv > 0.05f ? (vo[5].key - 70.0f) * 0.55f : -3.0f) - look_) * DT * 2.2f;
    hx += 0.35f * nod - 0.3f * look_; hy += nod - look_;
    for (i = 0; i < NK; i++) {
        f32 g = 0.0f;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0) { f32 d = (f32)(ev[vo[k].e].key - K0_ - i), l = vo[k].lv * exp2fx(-d * d * 1.1f); g = maxf(g, l); if (T - vo[k].at < DT * 0.99f && absf(d) < 1.5f) hit[i] = T; }
        e[i] += (g - e[i]) * DT * (g > e[i] ? 13.0f : 1.6f);
    }
    g_mode(G_MAX);
    for (i = 0; i < 34; i++) g_disc(240.0f * hs((uint32_t)i * 5u + 3u), 240.0f * hs((uint32_t)i * 5u + 4u), 0.6f + 0.7f * hs((uint32_t)i), 0.16f + 0.14f * sn(T * 0.15f + hs((uint32_t)i)));
    g_glow(hx, hy - 20.0f, 150.0f, 0.10f + 0.12f * all_lv);
    g_mode(G_PAINT);
    /* a strand for every key, low at the bottom. Quiet ones only drift; a sounding one shakes, as a string of its length would */
    for (n = 0; n < 2; n++) for (i = 0; i < NK; i++) {
        f32 u0 = (f32)i / (f32)(NK - 1), rx = lerpf(148.0f, hx + 6.0f, u0), ry = lerpf(238.0f, hy - 46.0f, u0), ey = lerpf(262.0f, -8.0f, u0), px = rx, py = ry, lt = (i % 3 == 0 ? 0.20f : i % 3 == 1 ? 0.13f : 0.165f) + 0.95f * e[i], since = T - hit[i];
        if ((e[i] > 0.04f) != n) continue;       /* (the lit ones over the others) */
        for (k = 1; k <= 18; k++) {
            f32 u = (f32)k / 18.0f, x = lerpf(rx, 246.0f, u), arch = 24.0f * sn(u * 0.5f) * (0.35f + u0), y = lerpf(ry, ey, smooth01(u)) - arch, run = hit[i] > 0.0f && since < 3.0f ? exp2fx(-(since * 1.1f - u) * (since * 1.1f - u) * 45.0f) : 0.0f, v;
            y += wind * 5.0f * u * sn(T * 0.16f - u * 0.7f + 0.012f * (f32)i) + e[i] * 9.0f * sn(u * 0.5f * (1.0f + (f32)(i % 3))) * sn(T * (1.3f + 0.03f * (f32)i));
            v = minf(1.0f, lt * (1.0f - 0.35f * u) + 0.45f * run * minf(1.0f, e[i] * 3.0f));
            g_line(px, py, x, y, 4.6f + 1.4f * e[i], v);
            px = x; py = y;
        }
    }
    /* who it grows on */
    for (n = 0; n < 2; n++) {                    /* the neck: a curve each side */
        f32 off = n ? 0.0f : 9.0f, sk = n ? 0.62f : 0.42f;
        for (k = 0; k < 12; k++) {
            f32 u = (f32)k / 12.0f, u1 = (f32)(k + 1) / 12.0f, y0 = lerpf(hy, 243.0f, u), y1 = lerpf(hy, 243.0f, u1);
            q[0] = lerpf(hx - 22.0f, 38.0f, u * u); q[1] = y0; q[2] = lerpf(hx + 42.0f, 154.0f, smooth01(u)) + off; q[3] = y0; q[4] = lerpf(hx + 42.0f, 154.0f, smooth01(u1)) + off; q[5] = y1 + 0.6f; q[6] = lerpf(hx - 22.0f, 38.0f, u1 * u1); q[7] = y1 + 0.6f;
            g_fill(q, 4, sk);
        }
    }
    q[0] = hx + 14.0f; q[1] = hy - 34.0f; q[2] = hx + 36.0f; q[3] = hy - 18.0f; q[4] = hx + 34.0f; q[5] = hy - 68.0f - 3.0f * exp2fx(-(T - vo[5].at) * 5.0f); g_fill(q, 3, 0.70f);
    q[0] = hx + 20.0f; q[1] = hy - 34.0f; q[2] = hx + 32.0f; q[3] = hy - 25.0f; q[4] = hx + 32.0f; q[5] = hy - 58.0f; g_fill(q, 3, 0.36f);
    for (k = 0; k < 9; k++) { f32 u = (f32)k / 8.0f; g_disc(lerpf(hx + 2.0f, hx - 44.0f, u), lerpf(hy + 3.0f, hy + 40.0f, u), lerpf(43.0f, 24.0f, u), 0.50f); }
    for (k = 0; k < 9; k++) { f32 u = (f32)k / 8.0f; g_disc(lerpf(hx, hx - 45.0f, u), lerpf(hy, hy + 36.0f, u), lerpf(42.0f, 23.0f, u), 0.78f); }
    /* the horn: it fills with light as more is played */
    horn_ += (all_lv - horn_) * DT * (all_lv > horn_ ? 4.0f : 0.8f);
    {
        f32 bx0 = hx - 14.0f, by0 = hy - 34.0f, tx0 = hx - 52.0f, ty0 = hy - 116.0f;
        g_mode(G_MAX); g_glow(tx0 + 4.0f, ty0 + 8.0f, 60.0f, 0.06f + 0.24f * horn_); g_glow(tx0 + 2.0f, ty0 + 4.0f, 22.0f, 0.12f + 0.5f * horn_); g_mode(G_PAINT);
        for (k = 0; k < 12; k++) {
            f32 u = (f32)k / 12.0f, u1 = (f32)(k + 1) / 12.0f, w = 10.5f * (1.0f - u), w1 = 10.5f * (1.0f - u1), nx = 0.90f, ny = -0.43f, l = clampf(horn_ * 1.25f * 12.0f - (f32)k + 1.0f, 0.0f, 1.0f), sk = 3.4f;
            q[0] = lerpf(bx0, tx0, u) - nx * w; q[1] = lerpf(by0, ty0, u) - ny * w + sk * (1.0f - u); q[2] = lerpf(bx0, tx0, u) + nx * w; q[3] = lerpf(by0, ty0, u) + ny * w - sk * (1.0f - u);
            q[4] = lerpf(bx0, tx0, u1) + nx * w1; q[5] = lerpf(by0, ty0, u1) + ny * w1 - sk * (1.0f - u1); q[6] = lerpf(bx0, tx0, u1) - nx * w1; q[7] = lerpf(by0, ty0, u1) - ny * w1 + sk * (1.0f - u1);
            g_fill(q, 4, (k & 1 ? 0.30f : 0.42f) + (k & 1 ? 0.45f : 0.58f) * l);
        }
        if (T - vo[5].at < DT * 0.99f) spark(tx0, ty0 + 4.0f, 14.0f + 60.0f * hs((uint32_t)spn), 6.0f + 16.0f * hs((uint32_t)spn + 9u), 5.0f + 5.0f * vo[5].vel);
    }
    for (k = 0; k < 6; k++) { f32 u = (f32)k / 5.0f; g_disc(hx + 17.0f - 27.0f * u + 1.5f * sn(T * 0.2f + u), hy - 41.0f + 20.0f * u * u, 10.0f - 5.5f * u, k & 1 ? 0.36f : 0.24f); }         /* forelock */
    {
        f32 op = all_lv < 0.05f || fractf(T * 0.17f) < 0.03f ? 0.0f : 0.72f + 0.4f * vo[5].lv, x = hx - 10.0f, y = hy + 1.0f;
        lids += (op - lids) * DT * (op > lids ? 6.0f : all_lv > 0.05f ? 16.0f : 1.6f);
        sleepy_eye(x, y, 11.5f, clampf(lids, 0.0f, 1.0f), 0.7f, -0.3f, 0.78f, 0.0f);
        for (k = 0; k < 3; k++) { f32 a = lids < 0.2f ? 0.06f + 0.09f * (f32)k : 0.90f + 0.07f * (f32)k, y1 = lids < 0.2f ? y - 3.5f : y; g_line(x + 10.5f * cs(a), y1 + 10.5f * sn(a), x + 17.0f * cs(a - 0.015f), y1 + 17.0f * sn(a - 0.015f), 2.2f, 0.0f); }
        g_ellipse(hx - 8.0f, hy + 24.0f, 10.0f, 6.0f, 0.0f, 0.60f);
        g_ellipse(hx - 57.0f, hy + 29.0f, 2.6f, 3.6f, 0.0f, 0.30f);
        g_arc(hx - 50.0f, hy + 37.0f, 10.0f, 0.08f, 0.32f, 2.2f, 0.18f);
    }
    sparks();
}

/* ---- 11: the rainbow planet --------------------------------------------------------------- */
#define NA 120
static void planet(void)
{
    static f32 rk[NA][NVO], rl[NA][NVO], turn, spd, gait, hop, hopv;
    static int head = -1;
    f32 cx = 120.0f, cy = 172.0f, R = 64.0f, y, go;
    int i, k, step;
    voices();
    spd += ((all_lv > 0.05f ? 0.045f + 0.055f * all_lv : 0.0f) - spd) * DT * 1.6f; go = clampf(spd * 14.0f, 0.0f, 1.0f);
    turn += spd * DT; gait = fractf(gait + DT * spd * 17.0f);
    step = (int)(turn * (f32)NA);
    while (head < step) { head++; for (k = 0; k < NVO; k++) { rk[head % NA][k] = vo[k].key; rl[head % NA][k] = vo[k].lv; } }
    for (k = 0; k < NVO; k++) { rk[head % NA][k] = vo[k].key; rl[head % NA][k] = maxf(rl[head % NA][k], vo[k].lv); }
    g_mode(G_MAX);
    for (i = 0; i < 40; i++) { f32 a = hs((uint32_t)i * 3u) - turn * 0.25f, r = 70.0f + 150.0f * hs((uint32_t)i * 3u + 1u); g_disc(cx + r * cs(a), cy + r * sn(a), 0.6f + 0.8f * hs((uint32_t)i), 0.22f + 0.16f * sn(T * 0.2f + hs((uint32_t)i))); }
    g_glow(cx, cy, 130.0f, 0.10f + 0.16f * all_lv);
    /* the rings: where it has been, each note as far out as it is high. It ran under what is on them, so a tune goes round */
    for (k = 0; k < NVO; k++) {
        f32 px = 0.0f, py = 0.0f; int have = 0;
        for (i = 0; i < NA - 6; i++) {
            int j = head - i; f32 age = (turn * (f32)NA - (f32)j) / (f32)NA, a, r, l, near_, v;
            if (j < 0) break;
            if (age < 0.0f) age = 0.0f;
            a = 0.75f - age - 0.028f; near_ = smooth01(age * 11.0f);
            r = lerpf(R + 17.0f + 1.5f * (f32)k, 80.0f + (rk[j % NA][k] - 36.0f) * 2.25f, near_);
            l = rl[j % NA][k]; r += 2.6f * vo[k].lv * sn(age * 9.0f - T * 0.8f) * near_;
            v = l < 0.03f ? 0.0f : (0.22f + 0.85f * l) * (1.0f - age * 1.02f) * (k == 5 ? 1.15f : 1.0f);
            { f32 x1 = cx + r * cs(a), y1 = cy + r * sn(a); if (have && v > 0.02f) g_line(px, py, x1, y1, k == 0 ? 8.0f : k == 5 ? 4.2f : 5.6f, minf(0.95f, v)); px = x1; py = y1; have = 1; }
        }
    }
    /* the planet, and what grows on it: it opens for the chord */
    g_mode(G_PAINT);
    for (i = 0; i < 16; i++) {
        f32 a = (f32)i / 16.0f - turn, c = cs(a), s = sn(a), lv = vo[i % NVO].lv, h = (i % 4 == 0 ? 19.0f : i % 4 == 2 ? 12.0f : 7.0f) * (0.8f + 0.35f * lv), x0 = cx + (R - 3.0f) * c, y0 = cy + (R - 3.0f) * s, x1 = cx + (R + h) * c, y1 = cy + (R + h) * s;
        if (y0 > 246.0f) continue;
        g_line(x0, y0, x1, y1, i % 4 == 0 ? 3.0f : 1.8f, 0.34f);
        if (i % 4 == 0) { for (step = 0; step < 3; step++) { f32 h0 = R + 5.0f + (6.0f + 1.5f * lv) * (f32)step, w = 9.5f - 2.2f * (f32)step, h1 = h0 + 10.0f + 2.0f * lv, t[6]; t[0] = cx + h0 * c - w * s; t[1] = cy + h0 * s + w * c; t[2] = cx + h0 * c + w * s; t[3] = cy + h0 * s - w * c; t[4] = cx + h1 * c; t[5] = cy + h1 * s; g_fill(t, 3, 0.26f + 0.07f * (f32)step + 0.40f * lv); } }
        else motif(i % 4 == 2 ? 1 : 3, x1, y1, 3.6f + 3.2f * lv, 0.42f + 0.55f * lv, 0.12f);
    }
    g_disc(cx, cy, R, 0.40f); g_disc(cx + 2.0f, cy + 3.0f, R - 2.6f, 0.23f);
    for (i = 0; i < 9; i++) { f32 a = ((f32)i + 0.6f * hs((uint32_t)i + 70u)) / 9.0f - turn, r = R * (0.70f + 0.12f * hs((uint32_t)i + 90u)), w = 3.0f + 4.0f * hs((uint32_t)i + 80u); g_disc(cx + r * cs(a), cy + r * sn(a), w, 0.155f); g_disc(cx + r * cs(a) + 1.2f, cy + r * sn(a) + 1.6f, w - 1.6f, 0.19f); }
    {                                            /* its own sleepy face */
        f32 fy = cy - 6.0f; int up = all_lv > 0.05f;
        for (k = -1; k <= 1; k += 2) { if (up && all_lv < 0.72f) { g_ellipse(cx + 17.0f * (f32)k, fy, 3.6f, 4.8f, 0.0f, 0.95f); g_disc(cx + 17.0f * (f32)k + 1.0f, fy - 1.5f, 1.3f, 0.2f); } else g_arc(cx + 17.0f * (f32)k, up ? fy + 2.0f : fy - 2.0f, 5.4f, up ? 0.54f : 0.04f, up ? 0.96f : 0.46f, 2.4f, 0.95f); g_ellipse(cx + 27.0f * (f32)k, fy + 9.0f, 6.0f, 3.4f, 0.0f, 0.42f); }
        if (up) g_ellipse(cx, fy + 9.0f, 3.4f, 2.0f + 4.0f * all_lv, 0.0f, 0.95f); else g_arc(cx, fy + 5.0f, 5.0f, 0.05f, 0.45f, 2.2f, 0.95f);
    }
    if (vo[5].e >= 0 && T - vo[5].at < DT * 0.99f) { hopv -= 34.0f + 70.0f * vo[5].vel; spark(cx + 24.0f, cy - R - 58.0f, 40.0f * (hs((uint32_t)spn) - 0.2f), -12.0f - 26.0f * hs((uint32_t)spn + 5u), 5.0f + 5.0f * vo[5].vel); }
    hopv += (-60.0f * hop - 7.0f * hopv) * DT; hop += hopv * DT;
    y = cy - R - 20.5f + minf(1.0f, hop) - 2.6f * go * absf(sn(gait));
    g_mode(G_MAX); g_glow(cx + 28.0f, y - 42.0f, 44.0f, 0.05f + 0.22f * vo[5].lv); g_glow(cx + 28.0f, y - 44.0f, 15.0f, 0.10f + 0.5f * vo[5].lv); g_mode(G_PAINT);
    unicorn(cx - 4.0f, y, 18.5f, 1.0f, 0.018f * go * sn(gait + 0.3f) + clampf(hopv * 0.0006f, -0.05f, 0.05f), gait, go, 0.92f, minf(1.0f, vo[5].lv * 1.4f), all_lv > 0.05f);
    sparks();
}

/* ---- 12: the carousel --------------------------------------------------------------------- */
static void carousel(void)
{
    static f32 turn, spd, bob[NVO], bobv[NVO], pcl[12], g_[NVO];
    int i, k, j, ord[NVO];
    f32 q[8], cx = 120.0f;
    voices();
    spd += ((all_lv > 0.05f ? 0.030f + 0.060f * all_lv : 0.0f) - spd) * DT * 1.3f; turn = fractf(turn + spd * DT);
    for (k = 0; k < 12; k++) { f32 g = 0.0f; for (i = 0; i < NVO; i++) if (vo[i].e >= 0 && ev[vo[i].e].key % 12 == k) g = maxf(g, vo[i].lv); pcl[k] += (minf(1.0f, g * 1.5f) - pcl[k]) * DT * (g > pcl[k] ? 14.0f : 2.0f); }
    g_mode(G_MAX);
    { f32 b[8] = {-3.0f, 40.0f, 243.0f, 40.0f, 243.0f, 210.0f, -3.0f, 210.0f}; g_fillv(b, 4, 40.0f, 0.10f + 0.16f * all_lv, 205.0f, 0.03f); }
    g_glow(cx, 96.0f, 125.0f, 0.10f + 0.24f * all_lv);
    g_mode(G_PAINT);
    /* the platform */
    g_ellipse(cx, 212.0f, 134.0f, 30.0f, 0.0f, 0.34f); g_ellipse(cx, 209.0f, 132.0f, 28.0f, 0.0f, 0.15f);
    for (i = 0; i < 16; i++) { f32 a = (f32)i / 16.0f + turn; g_line(cx + 34.0f * sn(a), 208.0f + 7.0f * cs(a), cx + 130.0f * sn(a), 209.0f + 27.0f * cs(a), 1.2f, 0.22f); }
    /* the middle: mirrors, that go round and catch the light */
    g_rect(cx - 27.0f, 48.0f, 54.0f, 162.0f, 0.12f);
    for (i = 0; i < 8; i++) {
        f32 a = (f32)i / 8.0f + turn, a1 = a + 0.125f, x0 = cx + 27.0f * sn(a), x1 = cx + 27.0f * sn(a1), l = maxf(0.0f, cs(a + 0.0625f));
        if (cs(a + 0.0625f) < 0.05f || x1 - x0 < 3.0f) continue;
        g_rect(x0 + 1.0f, 64.0f, x1 - x0 - 2.0f, 128.0f, 0.16f + 0.10f * l + 0.22f * all_lv * l);
        motif(i & 1 ? 1 : 0, 0.5f * (x0 + x1), 84.0f, 0.34f * (x1 - x0), 0.40f + 0.5f * vo[i % NVO].lv, 0.2f); motif(i & 1 ? 3 : 2, 0.5f * (x0 + x1), 172.0f, 0.30f * (x1 - x0), 0.36f + 0.4f * vo[i % NVO].lv, 0.2f);
    }
    /* six of them, a note each: as high up its pole as the note, and the far ones smaller */
    for (i = 0; i < NVO; i++) { ord[i] = i; for (j = i; j > 0 && cs((f32)ord[j] / 6.0f + turn) < cs((f32)ord[j - 1] / 6.0f + turn); j--) { k = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = k; } }
    for (j = 0; j < NVO; j++) {
        f32 a, z, x, y, r, lv, skin, d;
        i = ord[j]; a = (f32)i / 6.0f + turn; z = 0.5f + 0.5f * cs(a); x = cx + 91.0f * sn(a); r = lerpf(9.5f, 18.0f, z); lv = minf(1.0f, vo[i].lv * 1.5f);
        if (vo[i].e >= 0 && T - vo[i].at < DT * 0.99f) { bobv[i] -= 30.0f + 70.0f * vo[i].vel; if (i == 5 || vo[i].vel > 0.8f) spark(x + 1.5f * r, 150.0f - (vo[i].key - 36.0f) * 1.3f - 2.0f * r, 16.0f * (hs((uint32_t)spn) - 0.5f), -20.0f, 4.0f + 5.0f * vo[i].vel); }
        bobv[i] += (-70.0f * bob[i] - 4.5f * bobv[i]) * DT; bob[i] += bobv[i] * DT; g_[i] = fractf(g_[i] + DT * (0.15f + 0.7f * lv) * minf(1.0f, spd * 30.0f));
        y = lerpf(166.0f, 186.0f, z) - (vo[i].key - 36.0f) * lerpf(1.35f, 1.75f, z) + bob[i] + 3.0f * sn(T * 0.12f + 0.17f * (f32)i) * minf(1.0f, spd * 30.0f);
        g_line(x, 50.0f, x, lerpf(200.0f, 226.0f, z), lerpf(1.6f, 3.0f, z), 0.26f + 0.16f * z + 0.4f * lv);
        for (k = 0; k < 6; k++) g_line(x - 1.6f, 56.0f + 27.0f * (f32)k, x + 1.6f, 52.0f + 27.0f * (f32)k, 1.0f, 0.12f);
        g_mode(G_MAX); g_glow(x, y - 0.4f * r, r * 3.4f, 0.46f * lv); g_mode(G_PAINT);
        skin = lerpf(0.32f, 0.52f, z) + 0.48f * lv * lerpf(0.75f, 1.0f, z); d = 1.0f;
        unicorn(x, y, r, d, 0.012f * bobv[i] * 0.05f, g_[i], 0.35f + 0.5f * lv, minf(0.96f, skin), lv, lv > 0.07f);
        { f32 s = r * 0.42f; g_ellipse(x - 0.05f * r, y - 0.40f * r, s, s * 0.5f, 0.0f, skin * 0.45f); motif(i == 5 ? 0 : 1, x - 0.02f * r, y + 0.08f * r, s * 0.75f, minf(1.0f, skin * 0.5f + 0.5f * lv), skin); }
    }
    /* the canopy: twelve bulbs a side of the octave, lit for the notes that are sounding */
    for (i = 0; i < 24; i++) {
        f32 a = (f32)i / 24.0f + turn, a1 = a + 1.0f / 24.0f, x0 = cx + 134.0f * sn(a), x1 = cx + 134.0f * sn(a1), y0 = 38.0f + 13.0f * cs(a), y1 = 38.0f + 13.0f * cs(a1);
        if (cs(a + 0.02f) < 0.0f) continue;
        q[0] = cx + 9.0f * sn(a); q[1] = -34.0f; q[2] = cx + 9.0f * sn(a1); q[3] = -34.0f; q[4] = x1; q[5] = y1; q[6] = x0; q[7] = y0;
        g_fill(q, 4, i & 1 ? 0.50f + 0.18f * all_lv : 0.15f);
        g_ellipse(0.5f * (x0 + x1), 0.5f * (y0 + y1) + 1.0f, maxf(1.0f, 0.5f * (x1 - x0)), 11.0f, 0.0f, i & 1 ? 0.62f + 0.18f * all_lv : 0.22f);
    }
    for (i = 0; i < 24; i++) {
        f32 a = ((f32)i + 0.5f) / 24.0f + turn, x = cx + 134.0f * sn(a), y = 38.0f + 13.0f * cs(a), l = pcl[(i * 7) % 12];
        if (cs(a) < 0.0f) continue;
        g_mode(G_MAX); g_glow(x, y, 8.0f + 12.0f * l, 0.75f * l); g_mode(G_PAINT); g_disc(x, y, 2.6f + 1.4f * l, 0.36f + 0.64f * l);
    }
    for (i = 0; i < 9; i++) motif(i & 1 ? 1 : 0, 8.0f + 28.0f * (f32)i, 234.0f - 0.0006f * (28.0f * (f32)i - 112.0f) * (28.0f * (f32)i - 112.0f), 3.6f + 2.0f * vo[i % NVO].lv, 0.36f + 0.6f * vo[i % NVO].lv, 0.1f);
    sparks();
}

/* ==== the kitten's village ================================================================= */
static struct { f32 lids, gz, gy, sleep, br; } kt;
static void kit_mind(f32 lx, f32 ly)             /* what she looks at, and how awake she is */
{
    f32 op = all_lv < 0.05f || fractf(T * 0.19f) < 0.03f ? 0.0f : 0.80f + 0.35f * vo[5].lv;
    kt.br = sn(T * 0.17f);
    kt.sleep += ((all_lv < 0.06f ? 1.0f : 0.0f) - kt.sleep) * DT * (all_lv < 0.06f ? 0.9f : 3.0f);
    kt.gz += (clampf(lx, -1.0f, 1.0f) * (1.0f - kt.sleep) - kt.gz) * DT * 4.0f; kt.gy += (clampf(ly, -1.0f, 1.0f) - kt.gy) * DT * 4.0f;
    kt.lids += (op - kt.lids) * DT * (op > kt.lids ? 6.0f : all_lv > 0.05f ? 16.0f : 1.5f);
}
static void kit_head(f32 x, f32 y, f32 tilt)     /* tilt, in pixels: one ear up, one down */
{
    int i, k;
    f32 tw = 3.0f * exp2fx(-(T - vo[5].at) * 6.0f) * vo[5].vel;
    for (k = -1; k <= 1; k += 2) {
        f32 q[6], g = (f32)k, t = g * tilt;
        q[0] = x + g * 41.0f; q[1] = y - 5.0f + t; q[2] = x + g * 13.0f; q[3] = y - 30.0f + t; q[4] = x + g * (39.0f + tw); q[5] = y - 47.0f + t; g_fill(q, 3, 0.62f);
        q[0] = x + g * 36.0f; q[1] = y - 15.0f + t; q[2] = x + g * 21.0f; q[3] = y - 28.0f + t; q[4] = x + g * (36.0f + tw); q[5] = y - 38.0f + t; g_fill(q, 3, 0.76f);
    }
    g_ellipse(x, y, 43.0f, 34.0f, 0.0f, 0.62f);
    for (i = -1; i <= 1; i++) g_line(x + 8.0f * (f32)i, y - 31.0f + absf((f32)i), x + 6.5f * (f32)i, y - 22.0f + (i ? 0.0f : 3.0f), 3.4f, 0.50f);           /* a tabby */
    for (k = -1; k <= 1; k += 2) for (i = 0; i < 2; i++) g_line(x + (f32)k * 41.0f, y + 1.0f + 8.0f * (f32)i, x + (f32)k * 33.0f, y + 2.0f + 6.5f * (f32)i, 3.2f, 0.50f);
    g_ellipse(x, y + 14.0f, 19.0f, 12.5f, 0.0f, 0.90f);
    for (k = -1; k <= 1; k += 2) {
        f32 g = (f32)k;
        if (all_lv > 0.80f) g_arc(x + g * 18.0f, y + 4.0f + g * tilt * 0.4f, 7.5f, 0.54f, 0.96f, 2.6f, 0.05f);                /* very happy */
        else sleepy_eye(x + g * 18.0f, y + 1.0f + g * tilt * 0.4f, 8.6f, clampf(kt.lids, 0.0f, 1.0f), kt.gz, kt.gy, 0.62f, 0.05f);
        g_ellipse(x + g * 29.0f, y + 13.0f, 6.4f, 3.8f, 0.0f, 0.74f);
    }
    { f32 q[6]; q[0] = x - 3.6f; q[1] = y + 8.0f; q[2] = x + 3.6f; q[3] = y + 8.0f; q[4] = x; q[5] = y + 11.6f; g_fill(q, 3, 0.48f); }
    if (vo[5].lv > 0.30f) { g_ellipse(x, y + 17.5f, 4.4f, 2.0f + 4.4f * vo[5].lv, 0.0f, 0.10f); g_ellipse(x, y + 18.5f + 2.0f * vo[5].lv, 2.7f, 1.0f + 1.6f * vo[5].lv, 0.0f, 0.68f); }
    else { g_arc(x - 4.0f, y + 12.4f, 4.0f, 0.03f, 0.47f, 1.7f, 0.10f); g_arc(x + 4.0f, y + 12.4f, 4.0f, 0.03f, 0.47f, 1.7f, 0.10f); }
}
static void house_at(f32 x, f32 base, f32 w, f32 lv, int id)               /* a cottage: its windows are a note */
{
    static f32 puf[4][4], pr[4][4];
    f32 h = w * 0.62f, q[8], win = 0.24f + 0.74f * lv; int k;
    for (k = 0; k < 4; k++) if (pr[id][k] > 0.0f) {                         /* smoke, a puff for each time it is struck */
        puf[id][k] += DT * 0.32f; if (puf[id][k] > 1.0f) { pr[id][k] = 0.0f; continue; }
        {
            f32 u = puf[id][k], c = x + w * 0.27f + 9.0f * sn(u * 0.7f) * u, y = base - h - w * 0.62f - 40.0f * u, rr = pr[id][k] * (1.8f + 3.4f * u) * minf(1.0f, (1.0f - u) * 2.0f);
            g_disc(c, y, rr, 0.37f - 0.05f * u); g_disc(c + rr * 0.9f, y + rr * 0.5f, rr * 0.75f, 0.36f - 0.05f * u); g_disc(c - rr * 0.8f, y + rr * 0.7f, rr * 0.65f, 0.35f - 0.05f * u);
        }
    }
    if (vo[id].e >= 0 && T - vo[id].at < DT * 0.99f) { int b = 0; for (k = 0; k < 4; k++) if (pr[id][k] <= 0.0f || puf[id][k] > puf[id][b]) b = k; puf[id][b] = 0.0f; pr[id][b] = 0.6f + 0.5f * vo[id].vel; }
    g_rect(x + w * 0.20f, base - h - w * 0.58f, w * 0.15f, w * 0.40f, 0.34f);
    g_rect(x - w * 0.42f, base - h, w * 0.84f, h, 0.52f);
    q[0] = x - w * 0.56f; q[1] = base - h + w * 0.05f; q[2] = x - w * 0.24f; q[3] = base - h - w * 0.46f; q[4] = x + w * 0.24f; q[5] = q[3]; q[6] = x + w * 0.56f; q[7] = q[1]; g_fill(q, 4, id & 1 ? 0.30f : 0.36f);
    for (k = -3; k <= 3; k++) g_disc(x + w * 0.16f * (f32)k, base - h + w * 0.04f, w * 0.085f, id & 1 ? 0.25f : 0.31f);
    if (lv > 0.03f) { g_mode(G_MAX); g_glow(x - w * 0.20f, base - h * 0.52f, w * 0.75f, 0.62f * lv); g_mode(G_PAINT); }
    g_rect(x - w * 0.33f, base - h * 0.74f, w * 0.27f, h * 0.44f, win); g_rect(x - w * 0.205f, base - h * 0.74f, w * 0.03f, h * 0.44f, 0.40f); g_rect(x - w * 0.33f, base - h * 0.54f, w * 0.27f, w * 0.03f, 0.40f);
    g_rect(x + w * 0.06f, base - h * 0.62f, w * 0.24f, h * 0.62f, 0.28f); g_disc(x + w * 0.18f, base - h * 0.62f, w * 0.12f, 0.28f); g_disc(x + w * 0.24f, base - h * 0.30f, maxf(0.8f, w * 0.025f), 0.85f);
}
static void tree_at(f32 x, f32 base, f32 r, f32 lv, f32 sway)
{
    int k;
    g_line(x, base, x + sway * 0.4f, base - r * 1.3f, r * 0.30f, 0.26f);
    for (k = 0; k < 5; k++) g_disc(x + sway + r * 0.62f * cs((f32)k * 0.2f + 0.05f), base - r * 1.75f + r * 0.50f * sn((f32)k * 0.2f + 0.05f), r * 0.62f, 0.30f);
    g_disc(x + sway - r * 0.2f, base - r * 1.95f, r * 0.72f, 0.36f + 0.05f * lv);
    for (k = 0; k < 5; k++) g_disc(x + sway + r * 0.72f * cs(0.13f + 0.2f * (f32)k), base - r * 1.72f + r * 0.55f * sn(0.13f + 0.2f * (f32)k), r * (0.09f + 0.10f * lv), 0.60f + 0.32f * lv);                    /* fruit */
}
static void sky(f32 ground)
{
    f32 b[8] = {-3.0f, -3.0f, 243.0f, -3.0f, 243.0f, 100.0f, -3.0f, 100.0f}; int i;
    g_mode(G_MAX); g_fillv(b, 4, 0.0f, 0.10f, 96.0f, 0.34f);
    for (i = 0; i < 26; i++) g_disc(240.0f * hs((uint32_t)i * 3u + 5u), 62.0f * hs((uint32_t)i * 3u + 6u), 0.7f + 0.5f * hs((uint32_t)i), 0.42f + 0.2f * sn(T * 0.2f + hs((uint32_t)i)));
    g_mode(G_PAINT);
    g_ellipse(50.0f, ground + 4.0f, 105.0f, 26.0f, 0.0f, 0.29f); g_ellipse(200.0f, ground + 6.0f, 100.0f, 32.0f, 0.0f, 0.26f);
}
static const uint8_t NWHO[4] = {1, 2, 5, 4};     /* the neighbours: bunny, bear, owl, fox */
static const f32 NFUR[4] = {0.74f, 0.52f, 0.56f, 0.66f};

/* ---- 13: the kitten's garden --------------------------------------------------------------- */
static void garden(void)
{
    static f32 gr[QY][QX], glow_[QY][QX], bx = 128.0f, by = 100.0f, bvx, bvy, pop[4], popv[4];
    int i, j, k, s, up = all_lv > 0.05f;
    f32 hx, hy;
    voices();
    for (s = 0; s < 2; s++) {                    /* the wind in it: a note sets off a gust that rolls away over the beds */
        static f32 a[QY + 1][QX + 1];
        for (j = 0; j <= QY; j++) for (i = 0; i <= QX; i++) {
            f32 c = qh[j][i], l = i ? qh[j][i - 1] : c, r = i < QX ? qh[j][i + 1] : c, u = j ? qh[j - 1][i] : c, d = j < QY ? qh[j + 1][i] : c;
            a[j][i] = 42.0f * (l + r + u + d - 4.0f * c) - 6.0f * c - 1.5f * qv[j][i];
            for (k = 0; k < NVO; k++) if (T - vo[k].at < 0.15f && vo[k].at > 0.0f) { f32 dx = (f32)i - (key_x(vo[k].key) / 30.0f), dy = (f32)j - (k == 0 ? 4.0f : k == 5 ? 1.0f : 2.5f); a[j][i] += (50.0f + 300.0f * vo[k].vel * vo[k].vel) * exp2fx(-(dx * dx + dy * dy) * 0.8f); }
        }
        for (j = 0; j <= QY; j++) for (i = 0; i <= QX; i++) { qv[j][i] += a[j][i] * DT * 0.5f; qh[j][i] += qv[j][i] * DT * 0.5f; }
    }
    /* a butterfly is the tune. When it stops, it sleeps on her nose */
    if (up) { spring_z(&bx, &bvx, key_x(vo[5].key) * 0.9f + 12.0f + 12.0f * sn(T * 0.31f), 3.4f, 0.7f, DT); spring_z(&by, &bvy, 74.0f - (vo[5].key - 70.0f) * 3.4f + 7.0f * sn(T * 0.47f), 3.4f, 0.7f, DT); }
    else { spring_z(&bx, &bvx, 120.0f, 2.2f, 0.9f, DT); spring_z(&by, &bvy, 101.0f, 2.2f, 0.9f, DT); }
    kit_mind((bx - 120.0f) / 60.0f, (by - 95.0f) / 40.0f);
    hx = 120.0f + 4.0f * kt.gz; hy = 97.0f - 1.3f * kt.br - 1.5f * all_lv + 2.0f * kt.sleep;
    sky(96.0f);
    tree_at(4.0f, 122.0f, 17.0f, vo[4].lv, 1.5f * sn(T * 0.13f)); tree_at(238.0f, 122.0f, 19.0f, vo[3].lv, 1.5f * sn(T * 0.12f + 0.3f));
    g_rect(-2.0f, 116.0f, 244.0f, 30.0f, 0.32f);
    house_at(43.0f, 122.0f, 45.0f, vo[1].lv, 1); house_at(199.0f, 122.0f, 45.0f, vo[2].lv, 2);
    /* the neighbours come up behind the fence to sing their note of the chord */
    for (k = 0; k < 4; k++) {
        static const f32 NX[4] = {16.0f, 60.0f, 181.0f, 224.0f};
        f32 lv = vo[k + 1].lv; int sing = up && T - vo[k + 1].at < 0.9f;
        if (vo[k + 1].at > 0.0f && T - vo[k + 1].at < DT * 0.99f) popv[k] += 2.0f + 4.0f * vo[k + 1].vel;
        spring_z(&pop[k], &popv[k], lv > 0.05f ? 1.0f : 0.0f, 8.0f, 0.5f, DT);
        if (pop[k] > 0.05f) critter(NX[k], 168.0f - 30.0f * pop[k], 12.5f, NWHO[k], NFUR[k], 0.62f, 0.8f * lv * sn(T * 0.42f + 0.25f * (f32)k), clampf((bx - NX[k]) / 60.0f, -1.0f, 1.0f), -0.6f, sing, 1);
    }
    g_ellipse(120.0f, 146.0f, 40.0f, 30.0f, 0.0f, 0.58f); g_ellipse(120.0f, 136.0f, 31.0f, 14.0f, 0.0f, 0.42f);     /* her, in a scarf */
    kit_head(hx, hy, 2.0f * kt.gz);
    g_ellipse(hx + 1.0f, hy - 29.0f, 47.0f, 9.5f, 0.0f, 0.70f); g_ellipse(hx + 1.0f, hy - 31.0f, 45.0f, 8.0f, 0.0f, 0.83f);     /* a straw hat */
    for (i = 0; i < 5; i++) g_ellipse(hx + 1.0f, hy - 34.0f - 3.6f * (f32)i, 25.0f - 1.1f * (f32)(i * i) * 0.5f, 6.5f, 0.0f, i < 2 ? 0.45f : 0.83f);
    motif(3, hx + 21.0f, hy - 37.0f, 6.0f + 2.5f * vo[5].lv, 0.97f, 0.62f);
    /* the beds: the map of harmony, as the quilt was. What is played comes up and flowers, and stays a while */
    g_rect(-2.0f, 138.0f, 244.0f, 104.0f, 0.36f);
    for (j = 0; j < QY; j++) for (i = 0; i < QX; i++) {
        int pc = (i * 7 + j * 4 + 5) % 12;
        f32 q[8], cx, cy, g = 0.0f, d = absf((f32)i - 3.5f) + (f32)j, sz = 0.80f + 0.09f * (f32)j, grow, sway, top, tone; int c;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == pc) g = maxf(g, minf(1.0f, vo[k].lv * 1.35f) * smooth01((T - vo[k].at - 0.05f * d) * 5.0f));
        glow_[j][i] += (g - glow_[j][i]) * DT * (g > glow_[j][i] ? 9.0f : 2.2f); g = glow_[j][i];
        grow = g > 0.05f ? 0.75f + 0.25f * g : 0.16f; gr[j][i] += (grow - gr[j][i]) * DT * (grow > gr[j][i] ? 6.0f : 0.28f);
        quilt_at(i, j, 0.0f, &q[0], &q[1]); quilt_at(i + 1, j, 0.0f, &q[2], &q[3]); quilt_at(i + 1, j + 1, 0.0f, &q[4], &q[5]); quilt_at(i, j + 1, 0.0f, &q[6], &q[7]);
        cx = (q[0] + q[2] + q[4] + q[6]) * 0.25f; cy = (q[1] + q[3] + q[5] + q[7]) * 0.25f;
        for (c = 0; c < 4; c++) { q[2 * c] = cx + (q[2 * c] - cx) * 0.87f; q[2 * c + 1] = cy + (q[2 * c + 1] - cy) * 0.80f; }
        tone = 0.17f + 0.02f * (f32)(pc % 3) + 0.42f * g;
        g_fill(q, 4, tone);
        for (c = -1; c <= 1; c++) g_line(cx + 8.5f * (f32)c, q[1] + 3.0f, cx + 8.8f * (f32)c, q[5] - 3.0f, 1.3f, tone - 0.05f);
        grow = gr[j][i]; sway = clampf((qh[j][i + 1] - qh[j][i]) * 0.9f, -5.0f, 5.0f) + 1.2f * grow * sn(T * 0.21f + 0.13f * (f32)i + 0.2f * (f32)j) + 2.0f * g * sn(T * 0.8f + 0.1f * (f32)pc);
        top = cy + 6.0f - 17.0f * grow * sz;
        g_line(cx, cy + 6.0f, cx + sway, top, 2.0f, 0.44f + 0.1f * g);
        for (c = -1; c <= 1; c += 2) g_ellipse(cx + sway * 0.5f + (f32)c * (2.0f + 3.2f * grow), lerpf(cy + 6.0f, top, 0.45f), 1.8f + 2.8f * grow, 1.2f + 1.0f * grow, 0.0f, 0.46f + 0.08f * g);
        if (grow > 0.24f) {
            f32 r = (grow - 0.2f) * 9.2f * sz + 1.6f * g, v = 0.66f + 0.32f * g;
            if (pc % 4 == 2) { g_ellipse(cx + sway, top, r * 0.95f, r * 0.80f, 0.0f, v - 0.06f); g_ellipse(cx + sway, top, r * 0.42f, r * 0.80f, 0.0f, v); g_line(cx + sway, top - r * 0.7f, cx + sway + 1.5f, top - r * 1.2f, 2.0f, 0.42f); }       /* a pumpkin */
            else motif(pc % 4, cx + sway, top, r, v, 0.98f - 0.4f * g);
        }
    }
    for (i = 0; i < 17; i++) {                   /* a picket fence, and paws on it */
        f32 x = 2.0f + 14.8f * (f32)i, y = 134.0f - 0.35f * qh[0][i / 2], q[10];
        q[0] = x - 4.8f; q[1] = 153.0f; q[2] = x - 4.8f; q[3] = y; q[4] = x; q[5] = y - 6.0f; q[6] = x + 4.8f; q[7] = y; q[8] = x + 4.8f; q[9] = 153.0f; g_fill(q, 5, i & 1 ? 0.86f : 0.93f);
        if (i < 16) g_rect(x + 4.8f, 141.0f, 5.2f, 4.0f, 0.78f);
    }
    for (k = -1; k <= 1; k += 2) { f32 x = 120.0f + (f32)k * 25.0f; g_ellipse(x, 133.0f, 10.5f, 8.4f, 0.0f, 0.62f); g_ellipse(x, 136.0f, 8.0f, 5.4f, 0.0f, 0.90f); g_line(x - 2.8f, 136.0f, x - 2.8f, 140.0f, 1.2f, 0.50f); g_line(x + 2.8f, 136.0f, x + 2.8f, 140.0f, 1.2f, 0.50f); }
    {
        f32 fl = up ? 0.55f + 0.45f * sn(T * 3.1f) : 0.85f + 0.12f * sn(T * 0.17f);
        g_mode(G_MAX); g_glow(bx, by, 20.0f, 0.35f + 0.4f * vo[5].lv); g_mode(G_PAINT);
        for (k = -1; k <= 1; k += 2) { g_ellipse(bx + (f32)k * 5.4f * fl, by - 3.4f, 1.2f + 5.4f * fl, 5.8f, 0.0f, 0.97f); g_ellipse(bx + (f32)k * 4.2f * fl, by + 3.6f, 1.0f + 3.8f * fl, 4.0f, 0.0f, 0.86f); g_disc(bx + (f32)k * 6.0f * fl, by - 3.6f, 2.0f * fl, 0.58f); g_line(bx, by - 5.0f, bx + (f32)k * 3.4f, by - 10.0f, 1.0f, 0.10f); }
        g_line(bx, by - 4.5f, bx, by + 5.0f, 2.4f, 0.10f);
    }
}

/* ---- 14: music night ------------------------------------------------------------------------ */
static f32 pk_x(int key, int *black)             /* the keys of her piano, 36 to 79, across the whole screen */
{
    static const uint8_t W[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6}, B[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    int w = (key / 12 - 3) * 7 + W[key % 12];
    *black = B[key % 12];
    return ((f32)w + (*black ? 1.0f : 0.5f)) * (240.0f / 26.0f);
}
static void night(void)
{
    static f32 kd[44], px[2] = {84.0f, 156.0f}, pvx[2], pd[2], lan[12], lv_[12], lvv[12], dn[4], dnv[4], lean_, leanv;
    static struct { f32 x, y, a, r; int m; } fl[20];
    static int fn;
    int i, k, b, up = all_lv > 0.05f;
    f32 hx, hy, x, y, q[8], tgt[2];
    voices();
    for (i = 0; i < 44; i++) { f32 g = 0.0f; for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key == 36 + i) g = maxf(g, minf(1.0f, 0.35f + vo[k].lv) * (T - ev[vo[k].e].t < ev[vo[k].e].len ? 1.0f : 0.0f)); kd[i] += (g - kd[i]) * DT * (g > kd[i] ? 24.0f : 6.0f); }
    /* her paws go to the keys: the left with the chord, the right with the tune */
    tgt[0] = pk_x((int)(vo[T - vo[0].at < 0.45f ? 0 : 2].key + 0.5f), &b); tgt[1] = pk_x((int)((T - vo[5].at < 1.3f ? vo[5].key : vo[4].key) + 0.5f), &b);
    if (!up) { tgt[0] = 92.0f; tgt[1] = 148.0f; }
    tgt[0] = minf(tgt[0], 128.0f); tgt[1] = maxf(tgt[1], tgt[0] + 26.0f);
    for (k = 0; k < 2; k++) {
        f32 st = k ? minf(T - vo[5].at, T - vo[4].at) : minf(T - vo[0].at, T - vo[2].at);
        spring_z(&px[k], &pvx[k], tgt[k], 11.0f, 0.8f, DT); pd[k] += ((st < 0.16f ? 1.0f : up ? 0.25f : 0.0f) - pd[k]) * DT * 20.0f;
    }
    spring_z(&lean_, &leanv, ((px[0] + px[1]) * 0.5f - 120.0f) * 0.35f, 4.0f, 0.7f, DT);
    kit_mind((px[1] - 130.0f) / 60.0f, 0.5f - 0.9f * vo[5].lv);
    hx = 120.0f + lean_; hy = 104.0f - 1.3f * kt.br + 3.0f * kt.sleep + 2.6f * maxf(pd[0], pd[1]);
    sky(92.0f);
    { f32 my = 54.0f; g_mode(G_MAX); g_glow(217.0f, my, 38.0f, 0.42f); g_mode(G_PAINT); g_disc(217.0f, my, 11.5f, 0.95f); g_disc(213.0f, my - 3.0f, 2.4f, 0.86f); g_disc(220.0f, my + 4.0f, 3.0f, 0.87f); }
    tree_at(98.0f, 104.0f, 15.0f, vo[4].lv, 1.5f * sn(T * 0.13f)); tree_at(238.0f, 114.0f, 15.0f, vo[4].lv, 1.5f * sn(T * 0.11f + 0.4f));
    g_rect(-2.0f, 102.0f, 244.0f, 80.0f, 0.31f); g_ellipse(120.0f, 158.0f, 126.0f, 42.0f, 0.0f, 0.37f + 0.05f * all_lv);
    house_at(38.0f, 108.0f, 54.0f, vo[1].lv, 1); house_at(184.0f, 106.0f, 46.0f, vo[2].lv, 2);
    /* lanterns, a note each, hung in fifths: a chord is a few near together */
    for (i = 0; i < 12; i++) {
        f32 u = ((f32)i + 0.5f) / 12.0f, u1 = u + 1.0f / 12.0f, g = 0.0f; int pc = (i * 7 + 5) % 12;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == pc) { g = maxf(g, minf(1.0f, vo[k].lv * 1.4f)); if (T - vo[k].at < DT * 0.99f) lvv[i] += (i & 1 ? 1.0f : -1.0f) * (0.3f + 1.0f * vo[k].vel); }
        lan[i] += (g - lan[i]) * DT * (g > lan[i] ? 11.0f : 1.8f); lvv[i] += (-34.0f * lv_[i] - 1.3f * lvv[i]) * DT; lv_[i] += lvv[i] * DT;
        x = 240.0f * u; y = 7.0f + 19.0f * sn(fractf(u * 2.0f) * 0.5f);
        g_line(x, y, 240.0f * u1, 7.0f + 19.0f * sn(fractf(u1 * 2.0f) * 0.5f), 1.2f, 0.50f);
        { f32 lx = x + 12.0f * sn(lv_[i] * 0.16f), ly = y + 11.0f; g_line(x, y, lx, ly - 6.0f, 1.0f, 0.50f); g_mode(G_MAX); g_glow(lx, ly, 13.0f + 17.0f * lan[i], 0.12f + 0.75f * lan[i]); g_mode(G_PAINT); g_ellipse(lx, ly, 7.4f, 6.6f, 0.0f, 0.42f + 0.52f * lan[i]); g_ellipse(lx, ly, 3.0f, 6.6f, 0.0f, 0.50f + 0.50f * lan[i]); g_rect(lx - 3.0f, ly - 7.6f, 6.0f, 2.0f, 0.26f); g_rect(lx - 3.0f, ly + 5.6f, 6.0f, 2.0f, 0.26f); }
    }
    for (i = 0; i < 20; i++) if (fl[i].a > 0.0f) {                          /* what she plays goes up to the lanterns */
        f32 out = fl[i].x > 120.0f ? 1.0f : -1.0f;
        fl[i].y -= (62.0f * fl[i].a + 16.0f) * DT; fl[i].x += (out * (absf(fl[i].x - 120.0f) < 62.0f ? 34.0f : 3.0f) + 10.0f * sn(T * 0.4f + 0.21f * (f32)i)) * DT; fl[i].a -= DT * 0.36f;
        if (fl[i].a > 0.0f) { g_mode(G_MAX); g_glow(fl[i].x, fl[i].y, fl[i].r * 2.4f, 0.5f * fl[i].a); g_mode(G_PAINT); motif(fl[i].m, fl[i].x, fl[i].y, fl[i].r * minf(1.0f, fl[i].a * 2.5f), 0.97f, 0.65f); }
    }
    /* the neighbours: each dances to its own note of the chord */
    for (k = 0; k < 4; k++) {
        static const f32 NX[4] = {22.0f, 58.0f, 184.0f, 220.0f}, NY[4] = {164.0f, 150.0f, 150.0f, 164.0f};
        f32 lv = vo[k + 1].lv, hop;
        if (vo[k + 1].at > 0.0f && T - vo[k + 1].at < DT * 0.99f) dnv[k] -= 26.0f + 60.0f * vo[k + 1].vel;
        dnv[k] += (-90.0f * dn[k] - 6.0f * dnv[k]) * DT; dn[k] += dnv[k] * DT; hop = minf(0.0f, dn[k]);
        g_ellipse(NX[k], NY[k] + 1.0f, 14.0f + hop * 0.4f, 3.4f, 0.0f, 0.26f);
        critter(NX[k], NY[k] + hop, k == 0 || k == 3 ? 14.0f : 12.0f, NWHO[k], NFUR[k], up ? 0.55f + 0.45f * minf(1.0f, lv * 1.4f) : 0.12f, up ? sn(T * 0.417f + 0.5f * (f32)(k & 1)) * (0.4f + 0.6f * lv) : 0.0f, clampf((120.0f - NX[k]) / 60.0f, -1.0f, 1.0f), 0.0f, up && T - vo[k + 1].at < 0.7f, up);
    }
    g_ellipse(lerpf(120.0f, hx, 0.4f), 158.0f, 38.0f, 34.0f, 0.0f, 0.60f); g_ellipse(lerpf(120.0f, hx, 0.7f), 140.0f, 30.0f, 12.0f, 0.0f, 0.40f);
    kit_head(hx, hy, clampf(leanv * 0.05f, -2.0f, 2.0f) + 2.4f * all_lv * sn(T * 0.417f));
    /* the piano: every key of it is one of yours */
    g_rect(-2.0f, 171.0f, 244.0f, 22.0f, 0.44f); g_rect(-2.0f, 169.0f, 244.0f, 5.0f, 0.56f); g_rect(-2.0f, 190.0f, 244.0f, 4.0f, 0.20f);
    for (i = 0; i < 9; i++) { f32 l = vo[i % NVO].lv; motif(i & 1 ? 1 : 0, 15.0f + 26.2f * (f32)i, 182.0f, 5.0f + 1.6f * l, 0.60f + 0.36f * l, 0.44f); }
    for (i = 0; i < 44; i++) { x = pk_x(36 + i, &b); if (b) continue; g_rect(x - 4.3f, 194.0f, 8.6f, 48.0f, 0.95f - 0.32f * kd[i]); g_rect(x - 4.3f, 234.0f + 4.0f * kd[i], 8.6f, 8.0f, 0.80f - 0.24f * kd[i]); if (kd[i] > 0.05f) motif(1, x, 226.0f + 2.0f * kd[i], 3.6f * kd[i], 0.98f, 0.7f); }
    for (i = 0; i < 44; i++) { x = pk_x(36 + i, &b); if (b) { g_rect(x - 2.9f, 193.0f, 5.8f, 27.0f + 2.0f * kd[i], 0.08f + 0.50f * kd[i]); } }
    for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && T - vo[k].at < DT * 0.99f) { i = fn++ % 20; fl[i].x = pk_x(ev[vo[k].e].key, &b); fl[i].y = 190.0f; fl[i].a = 1.0f; fl[i].r = 4.0f + 4.5f * vo[k].vel; fl[i].m = k == 5 ? 0 : k & 1 ? 1 : 3; }
    for (k = 0; k < 2; k++) {                    /* arms */
        f32 g = k ? 1.0f : -1.0f, py = 193.0f + 5.0f * pd[k], sx = lerpf(120.0f, hx, 0.5f) + g * 27.0f;
        q[0] = lerpf(sx, px[k], 0.55f) + g * 5.0f; q[1] = 166.0f;
        g_line(sx, 150.0f, q[0], q[1], 17.0f, 0.60f); g_line(q[0], q[1], px[k], py - 3.0f, 15.5f, 0.62f);
        g_ellipse(px[k], py, 11.0f, 9.0f, 0.0f, 0.62f); g_ellipse(px[k], py + 3.0f, 8.4f, 5.6f, 0.0f, 0.90f); g_line(px[k] - 2.8f, py + 3.0f, px[k] - 2.8f, py + 7.0f, 1.2f, 0.50f); g_line(px[k] + 2.8f, py + 3.0f, px[k] + 2.8f, py + 7.0f, 1.2f, 0.50f);
    }
}

/* ==== 15: the village, walked about in: one ink ============================================= */
/* Twelve places, a note each, on paths: a place along is a fifth, a place down a major third. A note lights its place,
 * and whoever has that voice of the chord walks there; so a chord is who is where, and a change is a stroll */
static const f32 VX[HR][HC] = {{33.0f, 92.0f, 150.0f, 208.0f}, {28.0f, 88.0f, 148.0f, 211.0f}, {34.0f, 94.0f, 152.0f, 206.0f}};
static const f32 VY[HR][HC] = {{62.0f, 55.0f, 62.0f, 56.0f}, {137.0f, 143.0f, 135.0f, 141.0f}, {213.0f, 218.0f, 212.0f, 217.0f}};
static const uint8_t VK[HR][HC] = {{0, 1, 0, 2}, {2, 3, 1, 0}, {1, 0, 4, 2}};       /* cottage, tree, lamp, pond, flowers */
static struct { f32 x, y, vx, vy, fx, fy, ph, hop, hv, still, nap; int i, j, ti, tj; } wk[NVO];
static struct { f32 x, y, a; } ft[72];
static void place(int i, int j, f32 l, f32 sw)
{
    f32 x = VX[j][i], y = VY[j][i], q[10], w; int k;
    switch (VK[j][i]) {
    case 0: {                                    /* a cottage: windows, and a fire in the hearth */
        f32 win = 0.10f + 0.90f * l; w = 23.0f;
        for (k = 0; k < 3; k++) { f32 u = fractf(T * 0.22f + 0.333f * (f32)k); g_disc(x + 11.0f + 7.0f * sn(u * 0.6f) * u, y - 50.0f - 22.0f * u, (1.5f + 4.0f * u) * l * minf(1.0f, (1.0f - u) * 2.5f), 0.26f - 0.12f * u); }
        g_rect(x + 8.0f, y - 49.0f, 6.0f, 14.0f, 0.24f);
        g_rect(x - w + 4.0f, y - 23.0f, 2.0f * w - 8.0f, 23.0f, 0.18f + 0.10f * l);
        q[0] = x - w - 2.0f; q[1] = y - 21.0f; q[2] = x - w * 0.52f; q[3] = y - 42.0f; q[4] = x + w * 0.52f; q[5] = y - 42.0f; q[6] = x + w + 2.0f; q[7] = y - 21.0f; g_fill(q, 4, 0.29f + 0.12f * l);
        for (k = 0; k < 3; k++) g_line(x - w * (0.66f + 0.14f * (f32)k), y - 36.0f + 6.0f * (f32)k, x + w * (0.66f + 0.14f * (f32)k), y - 36.0f + 6.0f * (f32)k, 1.2f, 0.21f);
        for (k = 0; k < 2; k++) { f32 wx = x + (k ? 10.5f : -13.0f); g_rect(wx - 4.5f, y - 17.5f, 9.0f, 9.0f, win); g_rect(wx - 0.6f, y - 17.5f, 1.2f, 9.0f, 0.18f); g_rect(wx - 4.5f, y - 13.6f, 9.0f, 1.2f, 0.18f); }
        g_rect(x - 5.5f, y - 14.0f, 8.0f, 14.0f, 0.10f + 0.35f * l); g_disc(x - 1.5f, y - 14.0f, 4.0f, 0.10f + 0.35f * l); g_disc(x + 0.8f, y - 7.0f, 0.9f, 0.7f);
        break; }
    case 1:                                      /* a tree: its fruit */
        g_line(x, y, x + sw * 0.3f, y - 18.0f, 6.0f, 0.18f);
        for (k = 0; k < 6; k++) g_disc(x + sw + 13.0f * cs((f32)k / 6.0f), y - 30.0f + 9.5f * sn((f32)k / 6.0f), 9.5f, 0.21f + 0.10f * l);
        g_disc(x + sw - 3.0f, y - 35.0f, 11.0f, 0.29f + 0.12f * l);
        for (k = 0; k < 7; k++) { f32 a = 0.143f * (f32)k, r = k & 1 ? 14.0f : 8.0f; g_disc(x + sw * 1.1f + r * cs(a), y - 31.0f + r * 0.75f * sn(a), 2.0f + 2.0f * l, 0.38f + 0.62f * l); }
        break;
    case 2:                                      /* a lamp, and a bench to sit by it */
        g_rect(x + 8.0f, y - 9.0f, 17.0f, 2.6f, 0.30f + 0.14f * l); g_rect(x + 8.0f, y - 5.0f, 17.0f, 2.6f, 0.34f + 0.16f * l); g_rect(x + 9.5f, y - 3.0f, 2.0f, 4.0f, 0.22f); g_rect(x + 21.5f, y - 3.0f, 2.0f, 4.0f, 0.22f);
        g_line(x, y, x, y - 36.0f, 2.6f, 0.32f); g_line(x - 4.0f, y, x + 4.0f, y, 3.0f, 0.32f);
        g_disc(x, y - 41.0f, 6.6f, 0.24f + 0.76f * l); q[0] = x - 7.5f; q[1] = y - 45.0f; q[2] = x + 7.5f; q[3] = y - 45.0f; q[4] = x; q[5] = y - 53.0f; g_fill(q, 3, 0.36f);
        break;
    case 3:                                      /* a pond: its rings */
        g_ellipse(x, y - 13.0f, 27.0f, 14.0f, 0.0f, 0.27f); g_ellipse(x, y - 13.0f, 24.0f, 11.8f, 0.0f, 0.10f + 0.22f * l);
        for (k = 0; k < 3; k++) { f32 u = fractf(T * 0.35f + 0.333f * (f32)k), a = l * (1.0f - u); if (a > 0.03f) g_ellipse(x, y - 13.0f, 2.0f + 19.0f * u, 1.0f + 9.0f * u, 1.5f, 0.12f + 0.85f * a); }
        g_ellipse(x - 13.0f, y - 10.0f, 5.0f, 2.4f, 0.0f, 0.36f); motif(3, x - 13.0f, y - 12.5f, 2.6f + 2.4f * l, 0.45f + 0.55f * l, 0.2f);
        g_ellipse(x + 11.0f, y - 17.0f, 4.0f, 2.0f, 0.0f, 0.34f);
        break;
    default:                                     /* a flower bed, with a sign */
        g_ellipse(x, y - 9.0f, 25.0f, 11.0f, 0.0f, 0.15f);
        for (k = 0; k < 8; k++) { f32 fx = x - 19.0f + 5.5f * (f32)k, fy = y - 5.0f - 6.0f * (f32)(k & 1), h = 7.0f + 8.0f * l; g_line(fx, fy, fx + sw * 0.4f, fy - h, 1.4f, 0.30f); motif(k % 4 == 2 ? 1 : 3, fx + sw * 0.4f, fy - h, 3.0f + 2.4f * l, 0.42f + 0.58f * l, 0.2f); }
        break;
    }
}
static void walker(int v, f32 x, f32 y, f32 r, f32 fur, f32 lv, f32 ph, f32 go, f32 fx, f32 fy, int sing, f32 nap)
{
    static const uint8_t WHO[NVO] = {2, 1, 4, 5, 3, 0};
    int who = WHO[v], k, n, away = fy < -0.55f; f32 step = go * sn(ph), bob = go * absf(sn(ph)) * r * 0.16f, hy, hx, pale = minf(1.0f, fur + 0.24f), fxs = fx * r * 0.30f, by = y - r * 0.55f - bob;
    hy = y - r * (1.55f - 0.40f * nap) - bob; hx = x + fx * r * 0.10f + 0.05f * r * sn(ph) * go;
    for (n = 0; n < 2; n++) {                    /* first all of it in the dark, a little bigger, so that it stands clear */
        f32 o = n ? 0.0f : 1.7f, c = n ? fur : 0.0f, c2 = n ? fur - 0.16f : 0.0f, cp = n ? pale : 0.0f;
        for (k = -1; k <= 1; k += 2) { f32 g = (f32)k, lift = maxf(0.0f, g * step); g_ellipse(x + g * r * 0.36f + g * step * fx * r * 0.35f, y - r * 0.08f - lift * r * 0.30f, r * 0.30f + o, r * 0.20f + o, 0.0f, c2); }
        if (who == 0 || who == 4) for (k = 0; k < 5; k++) { f32 u = (f32)k * 0.25f; g_disc(x - fx * r * (0.6f + 0.7f * u) + (absf(fx) < 0.4f ? r * (0.5f + 0.5f * u) : 0.0f), by - r * 0.7f * u * u + 0.10f * r * sn(T * 0.4f + u * 0.5f), r * (who == 4 ? 0.20f + 0.18f * sn(0.5f * u + 0.05f) : 0.15f) + o, who == 4 && k == 4 ? cp : c); }
        if (who == 1 && (away || absf(fx) > 0.4f)) g_disc(x - fx * r * 0.75f, by + r * 0.10f, r * 0.26f + o, cp);
        g_ellipse(x, by, r * 0.66f + o, r * 0.62f + o, 0.0f, c);
        if (n && !away) g_ellipse(x + fxs * 0.8f, by + r * 0.08f, r * 0.38f, r * 0.40f, 0.0f, cp);
        for (k = -1; k <= 1; k += 2) { f32 g = (f32)k, up = lv > 0.3f && go < 0.3f ? 0.9f * lv : 0.0f, sx = x + g * r * 0.60f; g_line(sx, by - r * 0.15f, sx + g * r * 0.28f - g * step * fx * r * 0.35f, by + r * 0.28f - up * r * (0.95f + 0.25f * g * sn(T * 0.83f)), r * 0.26f + 2.0f * o, c2); }
        for (k = -1; k <= 1; k += 2) {
            f32 g = (f32)k, q[6], e = r + o * 1.3f;
            if (who == 1) { g_line(hx + g * r * 0.34f, hy - r * 0.6f, hx + g * r * (0.42f + 0.5f * nap) - fx * r * 0.25f * go, hy - r * (1.62f - 0.5f * nap) - bob * 0.6f, r * 0.40f + 2.0f * o, c); if (n && !away) g_line(hx + g * r * 0.35f, hy - r * 0.75f, hx + g * r * (0.42f + 0.5f * nap) - fx * r * 0.25f * go, hy - r * (1.55f - 0.5f * nap) - bob * 0.6f, r * 0.16f, cp); }
            else if (who == 2 || who == 3) { f32 er = r * (who == 3 ? 0.50f : 0.33f), ex = hx + g * r * (who == 3 ? 0.80f : 0.66f), ey = hy - r * 0.62f; g_disc(ex, ey, er + o, c); if (n && !away) g_disc(ex + fxs * 0.2f, ey, er * 0.58f, cp); }
            else { q[0] = hx + g * e * 0.94f; q[1] = hy - r * 0.20f; q[2] = hx + g * r * 0.14f - g * o; q[3] = hy - r * 0.62f; q[4] = hx + g * e * 0.80f; q[5] = hy - e * (who == 5 ? 1.12f : 1.36f); g_fill(q, 3, c); }
        }
        g_ellipse(hx, hy, r + o, r * 0.84f + o, 0.0f, c);
    }
    if (v == 5) { g_line(x - r * 0.50f, by - r * 0.42f, x + r * 0.50f, by - r * 0.42f, r * 0.26f, 0.98f); g_line(x - fx * r * 0.5f, by - r * 0.38f, x - fx * r * 0.9f + r * 0.1f, by + r * 0.10f + 0.1f * r * sn(T * 0.9f), r * 0.24f, 0.98f); }      /* the kitten has a scarf */
    if (away) { if (who == 0) for (k = -1; k <= 1; k++) g_line(hx + r * 0.22f * (f32)k, hy - r * 0.62f, hx + r * 0.20f * (f32)k, hy - r * 0.25f, r * 0.12f, fur - 0.22f); return; }
    hx += fxs; hy += r * 0.05f * fy;
    if (who == 0) for (k = -1; k <= 1; k++) g_line(hx + r * 0.20f * (f32)k, hy - r * 0.76f, hx + r * 0.17f * (f32)k, hy - r * (k ? 0.52f : 0.45f), r * 0.11f, fur - 0.24f);
    if (who == 5) for (k = -1; k <= 1; k += 2) g_disc(hx + (f32)k * r * 0.34f, hy, r * 0.38f, pale); else g_ellipse(hx, hy + r * 0.34f, r * 0.42f, r * 0.29f, 0.0f, pale);
    for (k = -1; k <= 1; k += 2) {
        f32 ex = hx + (f32)k * r * 0.38f, er = maxf(1.4f, r * 0.16f);
        if (nap > 0.5f || fractf(T * 0.21f + 0.17f * (f32)v) < 0.025f) g_arc(ex, hy - er * 0.4f, er * 1.1f, 0.05f, 0.45f, 1.3f, 0.0f);
        else if (lv > 0.62f) g_arc(ex, hy + er * 0.6f, er * 1.2f, 0.55f, 0.95f, 1.5f, 0.0f);
        else { g_ellipse(ex, hy, er, er * 1.25f, 0.0f, 0.0f); g_disc(ex + er * 0.3f, hy - er * 0.5f, maxf(0.6f, er * 0.36f), 1.0f); }
    }
    g_ellipse(hx, hy + r * 0.20f, r * 0.12f, r * 0.08f, 0.0f, 0.05f);
    if (sing) g_ellipse(hx, hy + r * 0.44f, r * 0.13f, r * 0.17f, 0.0f, 0.05f); else g_arc(hx, hy + r * 0.27f, r * 0.15f, 0.05f, 0.45f, 1.1f, 0.05f);
}
static void village(void)
{
    static const f32 WR[NVO] = {13.5f, 10.5f, 11.0f, 10.0f, 9.0f, 11.5f}, WF[NVO] = {0.58f, 0.80f, 0.70f, 0.62f, 0.74f, 0.76f}, OX[NVO] = {-10.0f, 10.0f, -17.0f, 17.0f, 1.0f, 0.0f};
    static f32 lit[HR][HC], sw[HR][HC], swv[HR][HC], rx[8], ry[8], ra[8], rv[8], quiet = 3.0f, nx[14], ny[14], na[14], nr[14];
    static int first = 1, ftn, rn, nn_;
    int i, j, k, n, ord[HR * HC + NVO]; f32 key[HR * HC + NVO];
    voices();
    if (first) for (first = 0, k = 0; k < NVO; k++) { static const uint8_t I0[NVO] = {0, 1, 3, 2, 1, 2}, J0[NVO] = {1, 0, 1, 2, 2, 1}; wk[k].i = wk[k].ti = I0[k]; wk[k].j = wk[k].tj = J0[k]; wk[k].x = VX[J0[k]][I0[k]] + OX[k]; wk[k].y = VY[J0[k]][I0[k]] + 9.0f; wk[k].fy = 1.0f; }
    quiet = all_lv > 0.05f ? 0.0f : quiet + DT;
    for (j = 0; j < HR; j++) for (i = 0; i < HC; i++) {
        int pc = (i * 7 + j * 4) % 12; f32 g = 0.0f;
        for (k = 0; k < NVO; k++) if (vo[k].e >= 0 && ev[vo[k].e].key % 12 == pc) {
            g = maxf(g, minf(1.0f, vo[k].lv * 1.5f));
            if (T - vo[k].at < DT * 0.99f) {      /* struck: its place lights, a ring runs out over the grass, and somebody is on the way */
                wk[k].ti = i; wk[k].tj = j; swv[j][i] += (k & 1 ? 1.0f : -1.0f) * (10.0f + 40.0f * vo[k].vel);
                rx[rn % 8] = VX[j][i]; ry[rn % 8] = VY[j][i]; ra[rn % 8] = 0.001f; rv[rn++ % 8] = vo[k].vel;
                if (k == 5) { nx[nn_ % 14] = wk[5].x; ny[nn_ % 14] = wk[5].y - 34.0f; na[nn_ % 14] = 1.0f; nr[nn_++ % 14] = 3.5f + 4.5f * vo[k].vel; }
            }
        }
        lit[j][i] += (g - lit[j][i]) * DT * (g > lit[j][i] ? 11.0f : 1.6f);
        swv[j][i] += (-40.0f * sw[j][i] - 3.0f * swv[j][i]) * DT; sw[j][i] += swv[j][i] * DT;
    }
    for (k = 0; k < NVO; k++) {                  /* the walking: along the paths, from one place to the next */
        f32 tox, toy, dx, dy, d, sp_, want; int far, last;
        if (quiet > 1.5f && quiet < 14.0f && fractf(T * 0.17f + 0.29f * (f32)k) < DT * 0.17f) { if (hs((uint32_t)(T * 7.0f) + (uint32_t)k) < 0.5f) wk[k].ti = (wk[k].ti + 1) % HC; else wk[k].tj = (wk[k].tj + 1) % HR; }       /* nobody playing: a wander */
        last = wk[k].i == wk[k].ti && wk[k].j == wk[k].tj; far = abs(wk[k].i - wk[k].ti) + abs(wk[k].j - wk[k].tj);
        tox = VX[wk[k].j][wk[k].i] + (last ? OX[k] : 0.3f * OX[k]); toy = VY[wk[k].j][wk[k].i] + 9.0f + (last ? (f32)(k % 3) * 2.0f : 0.0f); dy = toy - wk[k].y; if (absf(dy) > 14.0f) tox = VX[wk[k].j][wk[k].i] + (wk[k].i < 2 ? 29.0f : -29.0f) * smooth01((absf(dy) - 14.0f) * 0.08f); dx = tox - wk[k].x; if (absf(dy) > 14.0f) dx *= 2.2f; d = sqrtfx(dx * dx + dy * dy) + 0.01f;
        if (!last && d < 8.0f) { if (wk[k].i != wk[k].ti) wk[k].i += wk[k].ti > wk[k].i ? 1 : -1; else wk[k].j += wk[k].tj > wk[k].j ? 1 : -1; }
        want = quiet > 1.5f ? 15.0f : (k == 5 ? 62.0f : k == 0 ? 34.0f : 40.0f) + 15.0f * (f32)far;
        sp_ = last ? minf(want, d * 3.5f) : want; if (last && d < 1.5f) sp_ = 0.0f;
        wk[k].vx += (dx / d * sp_ - wk[k].vx) * DT * 8.0f; wk[k].vy += (dy / d * sp_ - wk[k].vy) * DT * 8.0f;
        for (i = 0; i < NVO; i++) if (i != k) { f32 ax = wk[k].x - wk[i].x, ay = (wk[k].y - wk[i].y) * 1.6f, ad = sqrtfx(ax * ax + ay * ay) + 0.1f; if (ad < 19.0f) wk[k].vx += ax / ad * (19.0f - ad) * 14.0f * DT; }
        wk[k].x = clampf(wk[k].x + wk[k].vx * DT, 11.0f, 229.0f); wk[k].y += wk[k].vy * DT;
        d = sqrtfx(wk[k].vx * wk[k].vx + wk[k].vy * wk[k].vy);
        { f32 o = wk[k].ph; wk[k].ph = fractf(o + DT * d / (WR[k] * 3.4f)); if (d > 8.0f && ((o < 0.5f) != (wk[k].ph < 0.5f))) { ft[ftn % 72].x = wk[k].x + (o < 0.5f ? 3.0f : -3.0f); ft[ftn % 72].y = wk[k].y; ft[ftn++ % 72].a = 1.0f; } }
        if (d > 6.0f) { wk[k].fx += (wk[k].vx / d - wk[k].fx) * DT * 9.0f; wk[k].fy += (wk[k].vy / d - wk[k].fy) * DT * 9.0f; } else { wk[k].fx += (0.0f - wk[k].fx) * DT * 5.0f; wk[k].fy += (1.0f - wk[k].fy) * DT * 5.0f; }
        wk[k].still = minf(1.0f, d / 22.0f); wk[k].nap += ((quiet > 14.0f ? 1.0f : 0.0f) - wk[k].nap) * DT * 1.5f;
        if (vo[k].at > 0.0f && T - vo[k].at < DT * 0.99f) wk[k].hv -= 34.0f + 62.0f * vo[k].vel;
        wk[k].hv += 330.0f * DT; wk[k].hop += wk[k].hv * DT; if (wk[k].hop > 0.0f) { wk[k].hop = 0.0f; wk[k].hv = 0.0f; if (wk[k].still < 0.3f && vo[k].lv > 0.35f && fractf(T * 0.833f) < 0.12f) wk[k].hv = -38.0f * vo[k].lv; }           /* there: a little dance */
    }
    /* the ground, its paths, and what light there is on it */
    g_mode(G_PAINT);
    g_rect(-2.0f, -2.0f, 244.0f, 244.0f, 0.045f);
    for (i = 0; i < 70; i++) { f32 x = 240.0f * hs((uint32_t)i * 2u + 700u), y = 240.0f * hs((uint32_t)i * 2u + 701u); g_line(x, y, x - 1.6f, y - 3.0f, 1.0f, 0.115f); g_line(x + 1.0f, y, x + 2.6f, y - 3.4f, 1.0f, 0.115f); }
    for (k = 0; k < 2; k++) {
        f32 w = k ? 13.0f : 16.0f, c = k ? 0.135f : 0.085f;
        for (j = 0; j < HR; j++) { g_line(-6.0f, VY[j][0] + 11.0f, VX[j][0], VY[j][0] + 9.0f, w, c); g_line(VX[j][3], VY[j][3] + 9.0f, 246.0f, VY[j][3] + 12.0f, w, c); for (i = 0; i < HC; i++) { if (i < HC - 1) g_line(VX[j][i], VY[j][i] + 9.0f, VX[j][i + 1], VY[j][i + 1] + 9.0f, w, c); if (j < HR - 1) { f32 px = VX[j][i], py = VY[j][i] + 9.0f; for (n = 1; n <= 8; n++) { f32 u = (f32)n * 0.125f, x = lerpf(VX[j][i], VX[j + 1][i], u) + (i < 2 ? 29.0f : -29.0f) * minf(1.0f, 1.5f * sn(u * 0.5f)), y = lerpf(VY[j][i] + 9.0f, VY[j + 1][i] + 9.0f, u); g_line(px, py, x, y, w * 0.8f, c); px = x; py = y; } } } }
    }
    for (i = 0; i < 72; i++) if (ft[i].a > 0.0f) { ft[i].a -= DT * 0.28f; if (ft[i].a > 0.0f) g_ellipse(ft[i].x, ft[i].y, 2.1f, 1.3f, 0.0f, 0.135f + 0.26f * ft[i].a); }           /* where they have been */
    g_mode(G_ADD);
    for (j = 0; j < HR; j++) for (i = 0; i < HC; i++) if (lit[j][i] > 0.02f) g_ellipse(VX[j][i], VY[j][i] + 6.0f, 33.0f, 15.0f, 0.0f, 0.10f * lit[j][i]), g_glow(VX[j][i], VY[j][i] - 14.0f, 54.0f, 0.27f * lit[j][i]);
    for (i = 0; i < 8; i++) if (ra[i] > 0.0f) { f32 u; ra[i] += DT * 0.75f; u = ra[i]; if (u >= 1.0f) { ra[i] = 0.0f; continue; } g_ellipse(rx[i], ry[i] + 6.0f, 12.0f + 66.0f * u, 6.0f + 32.0f * u, 2.0f, (0.12f + 0.34f * rv[i]) * (1.0f - u) * (1.0f - u)); }
    g_mode(G_PAINT);
    /* everything that stands up, from the back to the front */
    for (i = 0; i < HR * HC + NVO; i++) {
        key[i] = i < HR * HC ? VY[i / HC][i % HC] : wk[i - HR * HC].y; ord[i] = i;
        for (j = i; j > 0 && key[ord[j]] < key[ord[j - 1]]; j--) { k = ord[j]; ord[j] = ord[j - 1]; ord[j - 1] = k; }
    }
    for (i = 0; i < HR * HC + NVO; i++) {
        k = ord[i];
        if (k < HR * HC) { place(k % HC, k / HC, minf(1.0f, lit[k / HC][k % HC]), clampf(sw[k / HC][k % HC], -5.0f, 5.0f) + 0.8f * sn(T * 0.13f + 0.21f * (f32)k)); continue; }
        k -= HR * HC;
        g_ellipse(wk[k].x, wk[k].y + 0.5f, WR[k] * 0.8f, WR[k] * 0.26f, 0.0f, 0.03f);
        walker(k, wk[k].x, wk[k].y + wk[k].hop, WR[k], minf(0.84f, WF[k] + 0.08f * vo[k].lv), vo[k].lv, wk[k].ph, wk[k].still, wk[k].fx, wk[k].fy, vo[k].e >= 0 && T - vo[k].at < minf(0.8f, ev[vo[k].e].len), wk[k].nap);
    }
    for (i = 0; i < 14; i++) if (na[i] > 0.0f) { /* the kitten's tune, going up */
        na[i] -= DT * 0.55f; ny[i] -= (10.0f + 26.0f * na[i]) * DT; nx[i] += 9.0f * sn(T * 0.5f + 0.3f * (f32)i) * DT; if (na[i] <= 0.0f) continue;
        g_mode(G_MAX); g_glow(nx[i], ny[i], nr[i] * 2.2f, 0.4f * na[i]); g_mode(G_PAINT); g_ellipse(nx[i], ny[i], nr[i] * 0.62f, nr[i] * 0.48f, 0.0f, minf(1.0f, na[i] * 2.5f)); g_line(nx[i] + nr[i] * 0.52f, ny[i], nx[i] + nr[i] * 0.52f, ny[i] - nr[i] * 1.7f, 1.4f, minf(1.0f, na[i] * 2.5f)); g_line(nx[i] + nr[i] * 0.52f, ny[i] - nr[i] * 1.7f, nx[i] + nr[i] * 1.2f, ny[i] - nr[i] * 1.1f, 1.7f, minf(1.0f, na[i] * 2.5f));
    }
    g_mode(G_MAX);
    for (i = 0; i < 9; i++) { f32 x = 240.0f * hs((uint32_t)i + 800u) + 14.0f * sn(T * 0.06f + hs((uint32_t)i)), y = 240.0f * hs((uint32_t)i + 820u) + 10.0f * sn(T * 0.08f + hs((uint32_t)i + 9u)), b = maxf(0.0f, sn(T * 0.23f + hs((uint32_t)i + 5u))); g_glow(x, y, 6.0f, 0.35f * b); g_disc(x, y, 0.9f, 0.8f * b); }     /* fireflies */
}

int main(int argc, char **argv)
{
    int scene, f, n;
    f32 fps;
    if (argc < 5) return 2;
    scene = atoi(argv[1]); fps = (f32)atof(argv[3]); n = (int)((f32)atof(argv[4]) * fps);
    while (nev < NE && scanf("%f %d %d %f %d", &ev[nev].t, &ev[nev].key, &ev[nev].vel, &ev[nev].len, &ev[nev].mel) == 5) nev++;
    DT = 1.0f / fps;
    for (f = 0; f < n; f++) {
        char path[512];
        FILE *o;
        T = (f32)f * DT;
        g_clear();
        if (scene == 0) tine(); else if (scene == 1) cat(); else if (scene == 2) puffs(); else if (scene == 3) fluff(); else if (scene == 4) jellies(); else if (scene == 5) hills(); else if (scene == 6) bedtime(); else if (scene == 7) house(); else if (scene == 8) otters(); else if (scene == 9) bath(); else if (scene == 10) mane(); else if (scene == 11) planet(); else if (scene == 12) carousel(); else if (scene == 13) garden(); else if (scene == 14) night(); else village();
        snprintf(path, sizeof path, "%s/f%04d.pgm", argv[2], f);
        if (!(o = fopen(path, "wb"))) return 1;
        fprintf(o, "P5\n%d %d\n255\n", FB_W, FB_H);
        fwrite(g_fb, 1, FB_W * FB_H, o);
        fclose(o);
    }
    return 0;
}

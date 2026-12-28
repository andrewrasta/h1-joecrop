/* h1 - CHORDS mock-ups where a note has a place of its own and never leaves it: fifteen places, the scale's
 * notes from C to C, low on the left (or at the bottom). A chord is which four of them are going. A note two
 * chords share goes on as it was. Not in the firmware; see river.c.
 *
 *   0 lanes     the river again, its strands dead level: they start, run and stop
 *   1 fountain  a row of jets: the chord's four stand up, the next chord's burble
 *   2 choir     a row of small singers: the chord's four sing, the next chord's look up
 *
 *   still SCENE OUTDIR FPS SECONDS */
#include <stdio.h>
#include <stdlib.h>
#include "chords.h"

#define NP 15
static int place(int n) { static const int8_t D[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6}; return (n / 12 - 4) * 7 + D[n % 12]; }
static f32 hs(uint32_t x) { x = x * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (f32)(x >> 8) * (1.0f / 16777216.0f); }

static int voice_of(int e, int p)
{
    int v;
    for (v = 0; e >= 0 && v < NV; v++)
        if (place(notes[e][v]) == p)
            return v;
    return -1;
}
/* a place at a time: how much it sounds, 0..1, and how long since it was struck (shared: struck again, no gap) */
static f32 level(int p, f32 t, f32 *age)
{
    int e = ev_at(t), v = voice_of(e, p), was = voice_of(e - 1, p);
    f32 s;
    *age = 99.0f;
    if (t < 0.0f) return 0.0f;
    if (v >= 0) {
        s = t - EV[e].t - 0.05f * (f32)v;
        if (s >= 0.0f) {
            *age = s;
            return was >= 0 ? 1.0f : smooth01(s / 0.14f);
        }
        if (was < 0) return 0.0f;
        *age = t - EV[e - 1].t;
        return 1.0f;
    }
    if (was >= 0)
        return 1.0f - smooth01((t - EV[e].t) / 0.3f);
    return 0.0f;
}
static f32 hint(int p, f32 t)                    /* a place in the chord that would follow best */
{
    int e = ev_at(t), next[3], to[NV], v;
    top3(EV[e].ch, next);
    lead(notes[e], next[0], to);
    for (v = 0; v < NV; v++)
        if (place(to[v]) == p)
            return smooth01((t - EV[e].t - 0.6f) / 0.5f);
    return 0.0f;
}
static void words(f32 now, int below)
{
    int e = ev_at(now), cur = EV[e].ch, next[3], i;
    f32 age = now - EV[e].t, open = smooth01((age - 0.35f) / 0.4f);
    name(120.0f, 12.0f - 3.0f * exp2fx(-age * 7.0f), cur, 28.0f, 3.0f, 1.0f);
    if (!below) return;
    top3(cur, next);
    for (i = 0; i < 3; i++)
        name(i == 0 ? 120.0f : i == 1 ? 46.0f : 194.0f, i ? 217.0f : 214.0f, next[i], i ? 11.0f : 16.0f, i ? 1.2f : 1.8f, open * (i ? 0.45f : 0.95f));
}

/* ---- lanes ---------------------------------------------------------------------------- */
static void lanes(f32 now)
{
    int p, x, i, e = ev_at(now), next[3];
    f32 age, a, open = smooth01((now - EV[e].t - 0.35f) / 0.5f);
    for (p = 0; p < NP; p++) {
        f32 y = 200.0f - (f32)p * 9.6f, h = hint(p, now), l = level(p, now, &a);
        for (x = 4; x < 150; x += 12)
            g_disc((f32)x, y, 0.7f, 0.2f);
        for (x = 150; x >= 0; x--) {
            f32 t = now - (150.0f - (f32)x) / 34.0f, lv = level(p, t, &age), fade = sat(((f32)x + 6.0f) / 70.0f), w, run;
            if (lv < 0.02f) continue;
            /* light runs down a strand that itself keeps still; struck, it is fat and thins out */
            run = 0.5f + 0.5f * sin_turns((f32)x / 46.0f + now * 0.9f + (f32)p * 0.37f);
            w = lv * (2.4f + 1.4f * run + 5.0f * smooth01(age / 0.1f) * exp2fx(-age * 3.0f));
            g_vspan(x, y - w * 0.8f - 2.0f, y + w * 0.8f + 2.0f, 0.24f * fade * lv);
            g_vspan(x, y - w * 0.5f, y + w * 0.5f, (0.62f + 0.38f * run) * fade);
        }
        if (h > 0.0f)
            for (i = 0; i < 4; i++)
                g_disc(162.0f + 9.0f * (f32)i + 9.0f * fractf(now * 0.8f), y, 1.5f, h * (0.7f - 0.15f * (f32)i));
        if (l > 0.02f) {
            g_glow(150.0f, y, 12.0f + 12.0f * exp2fx(-a * 5.0f), l * (0.35f + 0.4f * exp2fx(-a * 5.0f)));
            g_disc(150.0f, y, l * (3.4f + 3.0f * exp2fx(-a * 5.0f)), 1.0f);
            for (i = 0; i < 9 && a < 0.9f; i++) {        /* a splash off the front of it */
                uint32_t k = (uint32_t)(p * 31 + e * 101 + i);
                f32 q = -0.2f + 0.4f * hs(k), sp = 45.0f + 70.0f * hs(k + 7u);
                f32 dx = 150.0f + sp * cos_turns(q) * a, dy = y + sp * sin_turns(q) * a - 30.0f * a + 130.0f * a * a;
                g_disc(dx, dy, 2.0f * (1.0f - a / 0.9f) + 0.4f, 1.0f - a / 0.9f);
            }
        }
    }
    top3(EV[e].ch, next);
    for (i = 0; i < 3; i++) {
        f32 size = i ? 11.0f : 17.0f, w = name_w(next[i], size);
        name(234.0f - w * 0.5f, (i == 0 ? 126.0f : i == 1 ? 78.0f : 180.0f) - size * 0.5f, next[i], size, i ? 1.2f : 1.9f, open * (i ? 0.45f : 1.0f));
    }
    words(now, 0);
}

/* ---- the fountain ----------------------------------------------------------------------- */
#define POOL 188.0f
#define GRAV 330.0f
static void fountain(f32 now)
{
    int p, k;
    f32 age;
    for (p = 0; p < NP; p++) {
        f32 x = 22.0f + 14.0f * (f32)p, l = level(p, now, &age), h = hint(p, now), H;
        g_line(x - 3.0f, POOL + 2.0f, x + 3.0f, POOL + 2.0f, 3.0f, 0.3f + 0.7f * l);
        for (k = 0; k < 40; k++) {               /* the drops: each where one let go some time ago has got to */
            f32 T = 1.6f, u = now / T + (f32)k / 40.0f, tau = fractf(u) * T, tb = now - tau, lb, hb, ab, vy, vx, y, dy, r;
            uint32_t id = (uint32_t)(ifloor(u) * 40 + k) * 16u + (uint32_t)p;
            lb = level(p, tb, &ab);
            hb = lb > 0.3f ? 0.0f : hint(p, tb);
            r = hs(id);
            H = lb * (84.0f + 34.0f * exp2fx(-ab * 4.0f) + 5.0f * sin_turns(tb * 1.67f + (f32)p * 0.2f)) * (0.86f + 0.14f * r) + 15.0f * hb * r;
            if (H < 2.0f || tb < 0.0f) continue;
            vy = sqrtfx(2.0f * GRAV * H);
            vx = (hs(id + 99991u) - 0.5f) * (lb > 0.3f ? 15.0f : 8.0f);
            y = POOL - vy * tau + 0.5f * GRAV * tau * tau;
            if (y > POOL) {                      /* back in the pool: a small ring */
                f32 land = 2.0f * vy / GRAV, q = (tau - land) / 0.35f;
                if (q < 1.0f && (k & 1))
                    g_ellipse(x + vx * land, POOL + 7.0f + 8.0f * hs(id + 5u), 2.0f + 9.0f * q, 0.8f + 2.6f * q, 1.0f, 0.55f * (1.0f - q));
                continue;
            }
            dy = -vy + GRAV * tau;
            g_line(x + vx * tau, y, x + vx * (tau - 0.022f), y - dy * 0.022f, 1.6f + 1.2f * r, 0.45f + 0.5f * r);
        }
        if (l > 0.02f) {                         /* the solid foot of the jet, and its light in the water */
            H = l * (84.0f + 34.0f * exp2fx(-age * 4.0f));
            if (voice_of(ev_at(now) - 1, p) < 0 && age < 0.7f) {       /* (a new one climbs as its water does) */
                f32 rise = sqrtfx(2.0f * GRAV * 100.0f) * age - 0.5f * GRAV * age * age;
                H = minf(H, maxf(rise, 1.0f));
            }
            g_beam(x, POOL, x, POOL - H * 0.8f, 5.5f, 2.0f, 0.95f * l, 0.15f * l, 0.0f);
            g_glow(x, POOL - H * 0.95f, 15.0f, 0.4f * l);
            g_glow(x, POOL + 8.0f, 14.0f, 0.35f * l);
        }
        if (h > 0.0f && l < 0.1f)
            g_glow(x, POOL, 9.0f, 0.4f * h);
    }
    for (k = 0; k < 3; k++) {                    /* the pool */
        int x;
        for (x = 8; x < 232; x += 4) {
            f32 y0 = POOL + 5.0f + 6.0f * (f32)k, f = 0.02f * (f32)(k + 2), s = now * (0.35f + 0.1f * (f32)k);
            g_line((f32)x, y0 + 1.1f * sin_turns((f32)x * f + s), (f32)x + 4.0f, y0 + 1.1f * sin_turns(((f32)x + 4.0f) * f + s), 1.1f, 0.42f - 0.12f * (f32)k);
        }
    }
    words(now, 1);
}

/* ---- the choir -------------------------------------------------------------------------- */
/* five kinds of them: ears, a sprout, horns, a curl, a bobble */
static void hat(int p, f32 x, f32 y, f32 w, f32 a, f32 l)
{
    int k;
    f32 s = 1.0f + 0.25f * l;
    switch (p % 5) {
    case 0: for (k = -1; k <= 1; k += 2) g_disc(x + 8.5f * (f32)k, y + 3.0f, 3.2f + w * 0.6f, a); break;
    case 1: g_line(x, y + 1.0f, x, y - 5.0f * s, w, a); g_line(x, y - 5.0f * s, x + 5.0f, y - 8.0f * s, w + 1.0f, a); g_line(x, y - 5.0f * s, x - 4.0f, y - 7.0f * s, w + 0.6f, a); break;
    case 2: for (k = -1; k <= 1; k += 2) g_line(x + 6.0f * (f32)k, y + 2.0f, x + 9.0f * (f32)k, y - 5.0f * s, w + 1.0f, a); break;
    case 3: g_arc(x + 2.5f, y - 2.5f, 3.4f * s, 0.35f, 1.15f, w, a); break;
    default: g_line(x, y + 1.0f, x, y - 4.0f * s, w, a); g_disc(x, y - 5.5f * s, 2.0f + w * 0.6f, a); break;
    }
}
static void singer(int p, f32 now)
{
    int front = p & 1, k;
    f32 age, l = level(p, now, &age), h = hint(p, now) * (1.0f - l), beat = fractf(now / 0.6f);
    f32 pop = l * exp2fx(-age * 5.0f) * sin_turns(minf(age * 2.2f, 0.5f)), x = 22.0f + 14.0f * (f32)p, r = 12.6f;
    f32 up = 8.0f * l + 14.0f * pop + 5.0f * h * sin_turns(0.5f * minf(1.0f, beat * 1.6f)) + 0.8f * sin_turns(now * 0.3f + (f32)p * 0.23f);
    f32 y = (front ? 168.0f : 132.0f) - up, foot = front ? 206.0f : 172.0f, a = 0.17f + 0.08f * (f32)front + 0.75f * l + 0.13f * h;
    f32 lean = l * 1.8f * sin_turns(now / 2.4f), ry = r - 1.2f + 1.0f * l + 2.0f * pop, ex = 4.4f, m = l * (0.8f + 0.2f * sin_turns(now * 5.0f + (f32)p));
    for (k = 0; k < 3 && l > 0.05f; k++) {       /* what it sings floats off */
        f32 q = fractf(now * 0.55f + (f32)k / 3.0f + (f32)p * 0.29f), tb = q / 0.55f;
        if (tb < age + 0.01f || voice_of(ev_at(now) - 1, p) >= 0)
            g_ring(x + lean + 5.0f * sin_turns(q * 1.3f + (f32)p * 0.4f), y - ry - 4.0f - 48.0f * q, 1.5f + 3.6f * q, 1.2f, l * 0.75f * (1.0f - q) * sat(q * 6.0f));
    }
    g_mode(G_PAINT);                             /* it stands in front of those behind */
    g_ellipse(x + lean, y, r + 1.6f, ry + 1.6f, 0.0f, 0.0f);
    g_rect(x - r - 1.6f, y, 2.0f * r + 3.2f, foot - y, 0.0f);
    hat(p, x + lean, y - ry, 3.4f, 0.0f, l);
    g_mode(G_MAX);
    hat(p, x + lean, y - ry, 1.8f, minf(1.0f, a * 1.25f), l);
    g_ellipse(x + lean, y, r, ry, 0.0f, a);
    {
        f32 q[8];
        q[0] = x + lean - 8.0f; q[1] = y + 9.0f; q[2] = x + lean + 8.0f; q[3] = y + 9.0f; q[4] = x + r; q[5] = foot; q[6] = x - r; q[7] = foot;
        g_fillv(q, 4, y + 9.0f, a * 0.6f, foot, a * 0.2f);
    }
    g_mode(G_PAINT);
    g_arc(x + lean, y, ry + 0.6f, 0.09f, 0.41f, 1.6f, 0.0f);     /* the chin, over the robe */
    for (k = -1; k <= 1; k += 2) {
        f32 cx = x + lean + (f32)k * ex, cy = y - 2.0f;
        if (l > 0.4f)                            /* singing: eyes shut in bliss */
            g_arc(cx, cy + 1.0f, 2.3f, 0.5f, 1.0f, 1.3f, 0.0f);
        else if (h > 0.3f)                       /* its turn may come: wide awake */
            g_disc(cx, cy, 1.9f, 0.0f);
        else
            g_line(cx - 1.8f, cy, cx + 1.8f, cy, 1.2f, 0.0f);
    }
    if (m > 0.1f)
        g_ellipse(x + lean, y + 5.4f, 1.6f + 1.8f * m, 0.6f + 3.7f * m, 0.0f, 0.0f);
    else
        g_line(x + lean - 1.5f, y + 5.0f, x + lean + 1.5f, y + 5.0f, 1.1f, 0.0f);
    g_mode(G_MAX);
}
static void choir(f32 now)
{
    int p;
    for (p = 0; p < NP; p += 2) singer(p, now);
    for (p = 1; p < NP; p += 2) singer(p, now);
    words(now, 1);
}

int main(int argc, char **argv)
{
    int f, n, scene;
    f32 fps;
    if (argc < 5) return 2;
    scene = atoi(argv[1]);
    fps = (f32)atof(argv[3]);
    n = (int)(fps * (f32)atof(argv[4]));
    play_through();
    for (f = 0; f < n; f++) {
        char path[512];
        FILE *o;
        f32 t = (f32)f / fps;
        g_clear();
        g_mode(G_MAX);
        if (scene == 0) lanes(t);
        else if (scene == 1) fountain(t);
        else choir(t);
        snprintf(path, sizeof path, "%s/f%04d.pgm", argv[2], f);
        if (!(o = fopen(path, "wb"))) return 1;
        fprintf(o, "P5\n%d %d\n255\n", FB_W, FB_H);
        fwrite(g_fb, 1, FB_W * FB_H, o);
        fclose(o);
    }
    return 0;
}

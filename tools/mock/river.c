/* h1 - a mock-up of CHORDS, the river: not in the firmware (tools/build_host.sh and the device build take
 * core/ only). It draws with core/gfx.c, so what it shows is what the panel could show, and plays a scripted
 * performance in C major instead of reading keys.
 *
 *   the four strands  the chord's four notes, as far apart as they really are: a semitone is SEMI pixels. A note
 *                     two chords share runs dead straight on, the others glide to theirs and stop there.
 *                     Time runs to the left
 *   the colour        the kind of chord: major gold, minor blue, dominant orange, half-diminished magenta
 *   the beach         down the left edge: the strands run into it, spread, and go to foam. A chord's change,
 *                     come all the way down the river, is the wave that breaks there, furthest where its notes are
 *   who is about      a sandpiper, most of the time. A crab lives in the sand: a dominant chord brings its eyes
 *                     up, a half-diminished one all of it, and then the sandpiper is off till it has gone
 *   on the right      what would follow well: the best with each strand's way there, two more by name
 *
 *   river OUTDIR FPS SECONDS      writes OUTDIR/f0000.pgm ... and inks.txt, a frame's colour a line */
#include <stdio.h>
#include <stdlib.h>
#include "chords.h"

#define NOWX 172.0f
#define SPEED 37.0f              /* pixels a second */
#define SEMI 5.6f                /* a semitone, in pixels */
static f32 note_y(int n) { return 126.0f - ((f32)n - 61.0f) * SEMI; }
enum { MAJOR, MINOR, DOMINANT, HALF_DIM };
static const uint8_t KIND[NCH] = {MAJOR, MINOR, MINOR, MAJOR, DOMINANT, MINOR, HALF_DIM};
static const uint8_t INK[4][3] = {{255, 206, 96}, {112, 176, 255}, {255, 122, 72}, {240, 104, 220}};

/* where a strand is at a time gone by: its note, glided to from the one before with no overshoot, and a breath
 * of water, the same for all four, so what is between them is only ever the chord */
static f32 strand(int v, f32 t, f32 *w)
{
    int e = ev_at(t);
    f32 age = t - EV[e].t, y = note_y(notes[e][v]);
    if (e > 0)
        y = lerpf(note_y(notes[e - 1][v]), y, smooth01(age / 0.5f));
    *w = 2.6f + 0.4f * (f32)(3 - v) + 2.4f * smooth01(age / 0.18f) * exp2fx(-age * 2.2f);
    return y + 0.9f * sin_turns(t * 0.3f);
}

/* ---- the beach ---------------------------------------------------------------------------- */
#define SHORE 57.0f              /* where the sea rests: sand to the left of it */
#define RUN 40.0f                /* the furthest a wave runs up */
#define TRAVEL ((NOWX - SHORE) / SPEED)          /* how long a chord takes to get there */
#define TURN 0.75f               /* a wave's life from where it breaks: up the sand to here, */
#define GONE 2.7f                /* and drawn back by here */
#define FIRST_ROW 4
static f32 hs(uint32_t x) { x = x * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (f32)(x >> 8) * (1.0f / 16777216.0f); }
static f32 sea[FB_H], wet[FB_H];                 /* each row's water's edge now, and how far up its sand is wet */
static f32 foam_now;
static f32 reach(f32 a) { return a <= 0.0f ? 0.0f : a < TURN ? ease_out(a / TURN) : 1.0f - smooth01((a - TURN) / (GONE - TURN)); }
static f32 ragged(int w, f32 y)                  /* every wave its own outline, 0..1 */
{
    f32 k = hs((uint32_t)w * 77u + 5u);
    return 0.5f + 0.27f * sin_turns(y / 97.0f + k) + 0.15f * sin_turns(y / 41.0f + k * 3.1f) + 0.08f * sin_turns(y / 19.0f + k * 7.7f);
}
static f32 tongues(int e, f32 y)                 /* 1 where a strand of that chord comes in, 0 between them */
{
    f32 s = 0.0f;
    int v;
    for (v = 0; v < NV; v++) {
        f32 d = (y - note_y(notes[e][v])) * (1.0f / 8.5f);
        s = maxf(s, exp2fx(-d * d));
    }
    return s;
}
static void shore(f32 now)                       /* the edge, row by row, and the water in it */
{
    int e = ev_at(now), here = ev_at(now - TRAVEL), y, w, i;
    int in = now > TRAVEL;                       /* (the river has got here) */
    foam_now = 0.0f;
    for (w = imax(0, e - 3); w <= e; w++) {
        f32 a = now - EV[w].t - TRAVEL;
        if (a > 0.0f)
            foam_now = maxf(foam_now, 1.0f - sat((a - 0.5f) / 2.0f));
    }
    for (y = 0; y < FB_H; y++) {
        f32 fy = (f32)y, base = SHORE + 2.5f * sin_turns(fy / 190.0f + 0.1f) + 1.0f * sin_turns(fy / 53.0f + now * 0.06f), up, dry = 0.0f;
        up = 3.0f + 2.5f * sin_turns(now / 2.9f + fy / 420.0f) + 1.5f * sin_turns(now / 1.7f - fy / 260.0f);   /* lapping, always */
        if (in)
            up += tongues(here, fy) * (4.0f + 1.5f * sin_turns(now / 1.3f + fy / 80.0f));
        for (w = imax(0, e - 3); w <= e; w++) {
            f32 a = now - EV[w].t - TRAVEL, far;
            if (a <= 0.0f) continue;
            far = RUN * (0.3f + 0.3f * ragged(w, fy) + 0.4f * tongues(w, fy));
            up = maxf(up, far * reach(a));
            dry = maxf(dry, a > TURN ? far * sat(1.0f - (a - TURN) / 5.0f) : 0.0f);
        }
        sea[y] = base - up;
        wet[y] = base - maxf(dry, up);
    }
    for (y = 0; y < FB_H; y++)                   /* the shallows, darker to the right */
        for (i = 0; i < 12; i++)
            g_rect(sea[y], (f32)y, 10.0f + 5.0f * (f32)i + 3.0f * sin_turns((f32)y / 90.0f + now * 0.05f), 1.0f, 0.24f - 0.018f * (f32)i);
}
static void sand(void)                           /* over what ran past the water's edge */
{
    int y, i;
    g_mode(G_PAINT);
    for (y = 0; y < FB_H; y++)
        g_rect(0.0f, (f32)y, sea[y], 1.0f, 0.0f);
    g_mode(G_MAX);
    for (y = 0; y < FB_H; y++)
        if (sea[y] - wet[y] > 0.5f)              /* wet, it shines */
            g_rect(wet[y], (f32)y, sea[y] - wet[y], 1.0f, 0.17f);
    for (i = 0; i < 230; i++) {
        f32 gx = (SHORE + 2.0f) * hs((uint32_t)i), gy = 239.0f * hs((uint32_t)i + 1000u);
        if (gx < sea[(int)gy] - 1.0f)
            g_disc(gx, gy, 0.5f + 0.6f * hs((uint32_t)i + 2000u), 0.18f + 0.24f * hs((uint32_t)i + 3000u));
    }
}
/* the crab: how far out of the sand it is, 0..1 */
#define CRAB_LAG 0.5f
#define CRAB_OUT (BAR + 0.5f)
static f32 crab_up(f32 now)
{
    int e = ev_at(now), i;
    f32 up = 0.0f;
    for (i = imax(0, e - 1); i <= e; i++) {
        f32 a = now - EV[i].t - CRAB_LAG;
        if (KIND[EV[i].ch] == HALF_DIM)
            up = maxf(up, smooth01(a / 0.45f) * (1.0f - smooth01((a - CRAB_OUT) / 0.35f)));
        else if (KIND[EV[i].ch] == DOMINANT)     /* (a look round, no more) */
            up = maxf(up, 0.42f * smooth01(a / 0.3f) * (1.0f - smooth01((a - 1.5f) / 0.2f)));
    }
    return up;
}
static void crab(f32 now)                        /* as big as the sandpiper is: its shell nine pixels across */
{
    static f32 cx = 22.0f, legs;
    f32 up = crab_up(now), to = 40.0f, y0 = 203.0f, y, d, out = sat((up - 0.6f) * 2.5f), look = 0.5f * sin_turns(now * 0.45f);
    int i, k;
    if (up < 0.01f) return;
    for (i = 194; i < 210; i++)
        to = minf(to, sea[i] - 11.0f);
    to = maxf(to - 7.0f + 7.0f * out * sin_turns(now * 0.55f), 9.0f);        /* sideways, up and down its patch */
    d = clampf(to - cx, -1.4f, 1.4f) * out;
    cx += d;
    legs += absf(d) * 0.2f;
    y = y0 + 8.0f * (1.0f - up);
    g_mode(G_PAINT);
    g_ellipse(cx, y, 6.0f, 4.2f, 0.0f, 0.0f);
    g_mode(G_MAX);
    for (k = -1; k <= 1; k += 2) {
        f32 s1 = (f32)k, wave = out * (0.5f + 0.5f * sin_turns(now / 0.6f + (k > 0 ? 0.0f : 0.5f))), ax = cx + s1 * 6.2f, ay = y - 2.0f - 3.4f * wave;
        for (i = 0; i < 3 && up > 0.5f; i++) {
            f32 st = 0.9f * sin_turns(legs + (f32)i * 0.33f + (k > 0 ? 0.5f : 0.0f)), lx = cx + s1 * (2.6f + 1.2f * (f32)i);
            g_line(lx, y + 1.4f, lx + s1 * 1.4f + st, y + 4.6f - 0.5f * (f32)i, 0.9f, 0.7f);
        }
        if (up > 0.5f) {                         /* an arm, and its claw, open and shut */
            g_line(cx + s1 * 3.8f, y - 0.6f, ax, ay, 1.1f, 0.85f);
            g_line(ax, ay, ax - s1 * 0.9f, ay - 2.4f, 1.2f, 1.0f);
            g_line(ax, ay, ax + s1 * (0.8f + 0.9f * wave), ay - 2.2f, 1.2f, 1.0f);
        }
        g_line(cx + s1 * 1.6f, y - 2.0f, cx + s1 * 1.8f, y - 4.0f, 0.9f, 0.9f);
        g_disc(cx + s1 * 1.8f + look * (1.0f - out), y - 4.6f, 1.15f, 1.0f);
    }
    g_ellipse(cx, y, 4.6f, 2.8f, 0.0f, 0.95f);
    if (up < 0.98f) {                            /* what is still under the sand (and not a pixel of the sea) */
        g_mode(G_PAINT);
        for (i = 0; i < 11; i++) {
            f32 ry = (f32)((int)(y0 + 3.0f - 2.0f * (1.0f - up)) + i);  /* (whole rows, or some of it shows through) */
            g_rect(cx - 10.0f, ry, clampf(sea[iclamp((int)ry, 0, FB_H - 1)] - 1.0f - cx + 10.0f, 0.0f, 20.0f), 1.0f, 0.0f);
        }
        g_mode(G_MAX);
        for (i = -3; i <= 3; i++)                /* the heap it comes up through */
            g_disc(cx + 1.8f * (f32)i, y0 + 3.0f - 0.12f * (f32)(9 - i * i) + 1.4f * hs((uint32_t)(i + 40)), 0.7f, 0.6f * sat(3.0f * (1.0f - up)));
    }
}

/* the sandpiper: away in the air from when the crab is out until it has gone; else seconds < 0 */
#define UP_FOR 1.7f
static void bird(f32 now)
{
    static f32 bx = 40.0f, step;
    f32 by = 222.0f + 5.0f * sin_turns(now * 0.06f), to = 99.0f, d, face, peck, s1, hx, hy, air = 0.0f;
    int i, y, e = ev_at(now);
    for (i = 0; i <= e; i++)
        if (KIND[EV[i].ch] == HALF_DIM) {
            f32 off = now - EV[i].t - CRAB_LAG - 0.2f, on = off - CRAB_OUT - 0.6f;
            if (off > 0.0f)
                air = maxf(air, minf(off / UP_FOR, 1.0f - sat(on / UP_FOR)));
        }
    if (air >= 1.0f) return;
    for (y = (int)by - 8; y < (int)by + 9; y++)
        to = minf(to, sea[iclamp(y, 0, FB_H - 1)]);
    to = maxf(to - 12.0f, 8.0f);
    if (air > 0.0f) {                            /* up over the beach and out of the top, or down again */
        f32 flap = sin_turns(now * 5.5f), x = bx + 13.0f * sin_turns(air * 0.8f), yy = by - 4.0f - 236.0f * air * (0.35f + 0.65f * air), w = 8.5f;
        int k;
        g_mode(G_PAINT);
        g_ellipse(x, yy, 7.0f, 4.5f, 0.0f, 0.0f);
        g_mode(G_MAX);
        g_ellipse(x, yy, 5.2f, 2.6f, 0.0f, 0.95f);
        g_disc(x + 5.0f, yy - 1.8f, 2.2f, 0.95f);
        g_line(x + 6.5f, yy - 1.6f, x + 10.5f, yy - 0.8f, 1.1f, 0.9f);
        g_line(x - 4.0f, yy, x - 8.5f, yy + 1.0f, 1.6f, 0.8f);
        for (k = 0; k < 2; k++) {                /* the wings: out, and down at the tips */
            f32 o = (f32)k * 2.5f - 1.0f, a = k ? 1.0f : 0.6f;
            g_line(x + o, yy - 1.0f, x + o - 2.5f, yy - 1.0f - w * 0.6f * flap, 2.6f, a);
            g_line(x + o - 2.5f, yy - 1.0f - w * 0.6f * flap, x + o - 6.0f, yy - 1.0f - w * 1.15f * flap, 1.7f, a);
        }
        return;
    }
    d = (to - bx) * (to < bx ? 0.4f : 0.1f);
    bx += d;
    step += minf(absf(d) * 0.2f, 0.24f);
    face = d < -0.12f ? -1.0f : 1.0f;
    peck = absf(d) < 0.12f ? 2.5f * sat(sin_turns(now * 1.4f) * 3.0f - 1.5f) : 0.0f;
    s1 = 2.4f * sin_turns(step);
    hx = bx + 4.6f * face; hy = by - 4.0f + peck;
    g_mode(G_PAINT);
    g_ellipse(bx, by, 6.6f, 4.6f, 0.0f, 0.0f);
    g_disc(hx, hy, 3.6f, 0.0f);
    g_mode(G_MAX);
    g_line(bx - 0.8f, by + 2.0f, bx - 0.8f + s1, by + 7.0f, 1.1f, 0.8f);
    g_line(bx + 0.8f, by + 2.0f, bx + 0.8f - s1, by + 7.0f, 1.1f, 0.8f);
    g_ellipse(bx, by, 5.0f, 3.1f, 0.0f, 0.95f);
    g_line(bx - 3.6f * face, by - 0.4f, bx - 7.0f * face, by + 0.4f, 1.7f, 0.8f);
    g_disc(hx, hy, 2.4f, 0.95f);
    g_line(hx + 2.0f * face, hy + 0.3f, hx + 5.8f * face, hy + 1.3f + peck, 1.1f, 0.9f);
}
static void surf(f32 now)                        /* what is on top of the strands: foam, spray, who is about */
{
    int e = ev_at(now), here = ev_at(now - TRAVEL), y, i, v, w;
    for (y = 0; y < FB_H; y++) {
        f32 fy = (f32)y, lace = 0.5f + 0.5f * sin_turns(fy / 13.0f + 0.3f * sin_turns(fy / 37.0f) + now * 0.05f);
        f32 k = maxf(foam_now, 0.25f), t = now > TRAVEL ? tongues(here, fy) : 0.0f, f = k * (0.55f + 0.45f * maxf(lace, t));
        g_rect(sea[y], fy, 2.0f + 10.0f * f * (0.4f + 0.6f * lace), 1.0f, 0.55f * f);
        g_rect(sea[y], fy, 1.6f + 5.0f * f, 1.0f, 0.5f + 0.5f * f);
    }
    for (i = 0; i < 46; i++) {                   /* bubbles turning in the wash */
        uint32_t id = (uint32_t)i;
        f32 fy = 236.0f * hs(id + 300u) + 2.0f * sin_turns(now * 0.2f + hs(id)), rr = 1.0f + 2.0f * hs(id + 90u), fx;
        fx = sea[iclamp((int)fy, 0, FB_H - 1)] + 7.0f + 26.0f * hs(id + 50u) * (0.4f + 0.6f * foam_now);
        g_ellipse(fx, fy, rr * 0.9f, rr * 1.3f, 1.0f, 0.12f + 0.6f * foam_now * hs(id + 70u));
    }
    for (w = imax(0, e - 2); w <= e; w++) {      /* where each strand of it breaks: spray, thrown up the beach */
        f32 a = now - EV[w].t - TRAVEL;
        if (a < 0.0f || a > 0.8f) continue;
        for (v = 0; v < NV; v++) {
            f32 y0 = note_y(notes[w][v]);
            g_glow(SHORE - 6.0f, y0, 20.0f, 0.55f * (1.0f - a / 0.8f));
            for (i = 0; i < 11; i++) {
                uint32_t id = (uint32_t)(w * 400 + v * 40 + i);
                f32 q = 0.5f + 0.34f * (hs(id) - 0.5f), sp = 35.0f + 75.0f * hs(id + 7u);
                g_disc(SHORE - 2.0f + sp * cos_turns(q) * a, y0 + sp * sin_turns(q) * a - 22.0f * a + 85.0f * a * a, 0.5f + 1.9f * (1.0f - a / 0.8f) * hs(id + 3u), 1.0f - a / 0.8f);
            }
        }
    }
    crab(now);
    bird(now);
}

static void river(f32 now)
{
    int x, v, i, e = ev_at(now), cur = EV[e].ch, next[3], to[NV];
    f32 age = now - EV[e].t, head[NV], hw, open = smooth01((age - 0.35f) / 0.5f), w;
    f32 mid;

    shore(now);

    /* the water between the banks, faint, and what floats on it */
    for (x = (int)SHORE - 6; x <= (int)NOWX; x++) {
        f32 t = now - (NOWX - (f32)x) / SPEED, a = 0.13f;
        if (t < 0.0f) continue;
        g_vspan(x, strand(3, t, &w), strand(0, t, &w), a);
    }
    for (i = 0; i < 26; i++) {
        f32 s = fractf((f32)i * 0.618f), fx = NOWX * (1.0f - fractf(now * SPEED * (0.75f + 0.35f * s) / NOWX + (f32)i * 0.377f));
        f32 t = now - (NOWX - fx) / SPEED, y0, y1;
        if (t < 0.0f) continue;
        y0 = strand(3, t, &w); y1 = strand(0, t, &w);
        g_line(fx, lerpf(y0, y1, s), fx + 3.0f + 5.0f * s, lerpf(y0, y1, s), 1.0f, 0.38f * sat((fx - SHORE) / 20.0f));
    }

    /* the changes go by: a row of dots that rises into a swell as it nears the beach, and the name under it */
    for (i = 0; i <= e; i++) {
        f32 cx = NOWX - (now - EV[i].t) * SPEED, u = smooth01((SHORE + 52.0f - cx) / 46.0f);
        int j;
        if (cx < SHORE - 2.0f) continue;
        for (j = 0; j < 14; j++)
            g_disc(cx, 54.0f + (f32)j * 11.5f, 0.8f, 0.3f * (1.0f - u));
        for (j = FIRST_ROW; j < FB_H && u > 0.02f; j++) {
            f32 bow = 5.0f * (ragged(i, (f32)j) - 0.5f) - 4.0f * tongues(i, (f32)j) * u, ww = (2.0f + 6.0f * ragged(i, (f32)j)) * u;
            g_rect(cx + bow, (f32)j, ww + 4.0f, 1.0f, 0.3f * u);
            g_rect(cx + bow, (f32)j, 1.0f + 1.2f * u, 1.0f, 0.75f * u);
        }
        name(cx + 14.0f, 219.0f, EV[i].ch, 11.0f, 1.3f, sat((cx - SHORE - 8.0f) / 22.0f) * (i == e ? 0.95f : 0.55f));
    }

    /* the strands, each a bright core in its own glow */
    for (v = 0; v < NV; v++) {
        f32 yp = 0.0f;
        for (x = (int)NOWX; x >= 0; x--) {
            f32 t = now - (NOWX - (f32)x) / SPEED, y, a, lo, hi, q;
            if (t < 0.0f) break;
            y = strand(v, t, &hw);
            if (x == (int)NOWX) yp = head[v] = y;
            q = ((f32)x - sea[iclamp((int)y, 0, FB_H - 1)]) / 34.0f;     /* the last of it: it spreads, and thins to foam */
            if (q <= 0.0f) break;
            q = smooth01(q);
            a = 0.3f + 0.7f * q;
            hw *= 1.0f + 1.7f * (1.0f - q);
            lo = minf(y, yp); hi = maxf(y, yp);
            g_vspan(x, lo - hw * 1.1f - 3.0f, hi + hw * 1.1f + 3.0f, 0.19f * a);
            g_vspan(x, lo - hw * 0.9f - 1.2f, hi + hw * 0.9f + 1.2f, 0.32f * a);
            g_vspan(x, lo - hw * 0.5f, hi + hw * 0.5f, (v == 0 || v == 3 ? 0.95f : 0.8f) * a);
            yp = y;
        }
    }

    sand();
    surf(now);

    /* what could come next: the best with each strand's way there, and two more by name */
    top3(cur, next);
    lead(notes[e], next[0], to);
    mid = 0.5f * (note_y(to[0]) + note_y(to[3]));
    for (v = 0; v < NV; v++) {
        f32 y1 = note_y(to[v]), px = NOWX + 7.0f, py = head[v];
        int k;
        for (k = 1; k <= 12; k++) {
            f32 u = (f32)k / 12.0f, qx = NOWX + 7.0f + 19.0f * open * u, qy = lerpf(head[v], y1, smooth01(u));
            if ((k + 12 - (int)(now * 7.0f) % 3) % 3)
                g_line(px, py, qx, qy, 1.5f, open * (0.6f - 0.42f * u));
            px = qx; py = qy;
        }
    }
    for (i = 0; i < 3; i++) {
        f32 size = i ? 10.0f : 14.0f, nw = name_w(next[i], size), ty = i == 1 ? mid - 52.0f : i ? mid + 52.0f : mid;
        name(238.0f - nw * 0.5f, ty - size * 0.5f, next[i], size, i ? 1.2f : 1.7f, open * (i ? 0.45f : 1.0f));
    }

    /* the heads, where the notes are now */
    for (v = 0; v < NV; v++) {
        f32 va = age - 0.03f * (f32)v, pop = va > 0.0f ? exp2fx(-va * 5.0f) : 0.0f;
        g_glow(NOWX, head[v], 13.0f + 9.0f * pop, (0.3f + 0.4f * pop));
        g_disc(NOWX, head[v], 3.6f + 2.6f * pop, 1.0f);
        if (va > 0.0f && va < 0.8f)
            g_ring(NOWX, head[v], 6.0f + 24.0f * ease_out(va / 0.8f), 1.3f, (1.0f - va / 0.8f) * 0.65f);
    }

    /* its name */
    name(120.0f, 14.0f - 3.0f * exp2fx(-age * 7.0f), cur, 28.0f, 3.0f, 1.0f);
}

int main(int argc, char **argv)
{
    int f, n, i;
    f32 fps, secs;
    char ipath[512];
    FILE *inks;
    if (argc < 4) {
        fprintf(stderr, "river OUTDIR FPS SECONDS\n");
        return 2;
    }
    fps = (f32)atof(argv[2]);
    secs = (f32)atof(argv[3]);
    play_through();
    for (i = 0; i < NEV; i++)
        printf("%s%s %d %d %d %d\n", ROOT[EV[i].ch], QUAL[EV[i].ch], notes[i][0], notes[i][1], notes[i][2], notes[i][3]);
    n = (int)(fps * secs);
    snprintf(ipath, sizeof ipath, "%s/inks.txt", argv[1]);
    if (!(inks = fopen(ipath, "w")))
        return 1;
    for (f = 0; f < n; f++) {
        char path[512];
        FILE *o;
        f32 t = (f32)f / fps;
        g_clear();
        g_mode(G_MAX);
        river(t);
        snprintf(path, sizeof path, "%s/f%04d.pgm", argv[1], f);
        if (!(o = fopen(path, "wb")))
            return 1;
        fprintf(o, "P5\n%d %d\n255\n", FB_W, FB_H);
        fwrite(g_fb, 1, FB_W * FB_H, o);
        fclose(o);
        {
            int e = ev_at(t), was = e ? EV[e - 1].ch : EV[e].ch, c;
            f32 u = smooth01((t - EV[e].t) / 0.16f);
            for (c = 0; c < 3; c++)
                fprintf(inks, "%d ", (int)lerpf((f32)INK[KIND[was]][c], (f32)INK[KIND[EV[e].ch]][c], u));
            fputc('\n', inks);
        }
    }
    fclose(inks);
    return 0;
}

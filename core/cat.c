/* h1 - MOCHI's picture: a black cat at a small electric piano that leans across the screen. Each note is slapped as it sounds,
 * on its own key: what is low by the left paw, what is high by the right, and quick notes by turns. The keys shown are two
 * octaves, and what is played decides which. The harder it is played the more it bounces, and the wider it sings.
 * The cat is outlines, traced from its sheet by tools/mock/cat_pack.py; the arms are drawn, to reach any key. */
#include "internal.h"
#include "gfx.h"
#ifndef H1_HAMSTER
#include "cat_data.h"

#define LINE 2.5f
#define KW (240.0f / 14.0f)      /* a white key */
#define SIZE 0.74f               /* of the sheet the cat is from */
#define NFLOAT 4

typedef struct Sp { f32 x, v; } Sp;
typedef struct Paw {
    Sp x, y;
    f32 at, since, vel;          /* where its notes are, seconds since it struck, how hard */
    f32 sum;                     /* of the places of the notes it took in one go */
    int n;
} Paw;
static struct {
    Paw p[2];
    Sp hop, lean, tilt, nod, jolt, look;
    f32 loud;
    struct { f32 age, x, y, vel; int kind; } f[NFLOAT];      /* notes and hearts, going up at the sides */
    f32 calm[2];                 /* seconds since the last of those, on either side */
    f32 chord;                   /* seconds a chord has been held */
    Sp tail;
    int nf, wide;                /* how many there have been; how many keys are down */
    int mid;                     /* the C in the middle of the keys shown */
    int last, up;                /* the paw that struck last; it has been set up */
    uint32_t ser[NVOICE];
    int8_t who[NVOICE];          /* the paw on this voice's key, or -1 */
} C;

static SMALL f32 sp(Sp *s, f32 to, f32 hz, f32 z, f32 dt)
{
    int i;
    for (i = 0; i < 4; i++)
        spring_z(&s->x, &s->v, to, hz * H1_TAU, z, dt * 0.25f);
    return s->x;
}

/* ---- curves -------------------------------------------------------------------------- */
#define NPT 160
static f32 pt[2 * NPT];
static int np;
static SMALL void curve(const f32 *q, int n, int closed, int steps)      /* smoothly through every one of them */
{
    int i, j, k, m = closed ? n : n - 1;
    np = 0;
    for (i = 0; i < m; i++) {
        const f32 *g[4];
        for (j = 0; j < 4; j++)
            g[j] = &q[2 * (closed ? (i + j - 1 + n) % n : iclamp(i + j - 1, 0, n - 1))];
        for (k = 0; k < steps && np < NPT - 1; k++, np++) {
            f32 u = (f32)k / (f32)steps;
            for (j = 0; j < 2; j++)
                pt[2 * np + j] = 0.5f * (2.0f * g[1][j] + (g[2][j] - g[0][j]) * u + (2.0f * g[0][j] - 5.0f * g[1][j] + 4.0f * g[2][j] - g[3][j]) * u * u
                                         + (3.0f * g[1][j] - g[0][j] - 3.0f * g[2][j] + g[3][j]) * u * u * u);
        }
    }
    if (!closed) {
        pt[2 * np] = q[2 * n - 2];
        pt[2 * np + 1] = q[2 * n - 1];
        np++;
    }
}

static SMALL void inked(f32 a)                   /* what is in pt, filled over what is there */
{
    int16_t *o = g_area_pts();
    uint16_t end = (uint16_t)np;
    int i;
    for (i = 0; i < 2 * np; i++)
        o[i] = (int16_t)(clampf(pt[i], -400.0f, 700.0f) * 16.0f);
    g_mode(G_PAINT);
    g_area(&end, 1, a);
    g_mode(G_MAX);
}

/* ---- the traced pieces --------------------------------------------------------------- */
typedef struct Put { f32 x, y, xx, xy, yx, yy, jaw; } Put;      /* jaw: how far the mouth is open, 1 as drawn */

static SMALL void placed(Put *p, f32 x, f32 y, f32 kx, f32 ky, f32 turn)
{
    f32 c = cos_turns(turn) * 0.25f, s = sin_turns(turn) * 0.25f;
    p->x = x; p->y = y;
    p->xx = c * kx; p->xy = -s * ky;
    p->yx = s * kx; p->yy = c * ky;
    p->jaw = 1.0f;
}

/* a piece as it is put: moved by dx, dy of its own units, its shade and its ink as given */
static void piece(const Put *p, const uint8_t *d, f32 dx, f32 dy, f32 shade, f32 a)
{
    uint16_t end[16];
    int16_t *o = g_area_pts();
    int n = 0, loops = 0, kind = *d;
    dx *= 4.0f; dy *= 4.0f;
    g_mode(G_PAINT);
    for (;;) {
        int c, x, y;
        if (*d != kind || loops == 16) {
            g_area(end, loops, kind == CO_PAPER ? 0.0f : (kind == CO_SHADE ? shade : 1.0f) * a);
            n = loops = 0;
            kind = *d;
            if (kind == 255)
                break;
        }
        c = d[1] | d[2] << 8;
        x = (int16_t)(d[3] | d[4] << 8);
        y = (int16_t)(d[5] | d[6] << 8);
        d += 7;
        if (n + c > AREA_N)
            break;
        for (;;) {
            f32 u = (f32)x, v = (f32)y;
            if (p->jaw != 1.0f && v > -212.0f)   /* (under the lip) */
                v = -212.0f + (v + 212.0f) * p->jaw;
            u += dx; v += dy;
            o[2 * n] = (int16_t)(clampf(p->x + u * p->xx + v * p->xy, -900.0f, 1200.0f) * 16.0f);
            o[2 * n++ + 1] = (int16_t)(clampf(p->y + u * p->yx + v * p->yy, -900.0f, 1200.0f) * 16.0f);
            if (!--c)
                break;
            x += (int8_t)d[0];
            y += (int8_t)d[1];
            d += 2;
        }
        end[loops++] = (uint16_t)n;
    }
    g_mode(G_MAX);
}

/* ---- the cat ------------------------------------------------------------------------- */
/* A soft tube along what is in pt, r0 to each side of it where it starts and r1 where it ends, with nothing in it. out 0: a
 * tail, round at its end. Else an arm, and which way is out: its line starts at the neck, up above, and goes round the shoulder. */
static SMALL void tube(f32 r0, f32 r1, f32 out)
{
    f32 a[2 * 34], b[2 * 34];
    int i, na = 0, nb = 0, n = imin(np, 26), from = 0;
    for (i = 0; i < n; i++) {
        int l = imax(i - 1, 0), m = imin(i + 1, n - 1);
        f32 dx = pt[2 * m] - pt[2 * l], dy = pt[2 * m + 1] - pt[2 * l + 1], k = rsqrtf(dx * dx + dy * dy + 1.0e-3f), r = lerpf(r0, r1, (f32)i / (f32)(n - 1)), nx = -dy * k, ny = dx * k;
        if (out * nx < 0.0f || out == 0.0f)
            nx = -nx, ny = -ny;
        if (!i && out != 0.0f) {                 /* down from the neck, round the shoulder, and off the way the arm goes */
            const f32 x0 = pt[0] + out * 1.0f, y0 = pt[1] - 22.0f, x3 = pt[0] + nx * r, y3 = pt[1] + ny * r;
            for (; na < 7; na++) {
                f32 u = (f32)na * (1.0f / 7.0f), w = 1.0f - u, c1 = 3.0f * w * w * u, c2 = 3.0f * w * u * u;
                a[2 * na] = w * w * w * x0 + c1 * (x0 + out * 10.0f) + c2 * (x3 - dx * k * 9.0f) + u * u * u * x3;
                a[2 * na + 1] = w * w * w * y0 + c1 * (y0 + 5.0f) + c2 * (y3 - dy * k * 9.0f) + u * u * u * y3;
            }
            from = 6;
        }
        a[2 * na] = pt[2 * i] + nx * r; a[2 * na++ + 1] = pt[2 * i + 1] + ny * r;
        b[2 * nb] = pt[2 * i] - nx * r; b[2 * nb++ + 1] = pt[2 * i + 1] - ny * r;
    }
    if (out == 0.0f)
        g_ring(pt[2 * n - 2], pt[2 * n - 1], r1, LINE, 1.0f);
    for (np = 0; from + np < na; np++)
        pt[2 * np] = a[2 * (from + np)], pt[2 * np + 1] = a[2 * (from + np) + 1];
    for (i = nb - 1; i >= 0; i--, np++)
        pt[2 * np] = b[2 * i], pt[2 * np + 1] = b[2 * i + 1];
    inked(0.0f);
    g_poly(a, na, 0, LINE, 1.0f);
    i = 0;
    if (out != 0.0f && (b[2 * nb - 2] - b[0]) * out > -14.0f) {      /* the near side, from out of its chest */
        f32 q[8];
        i = nb / 2;
        q[0] = b[0] - out * 15.0f; q[1] = b[1] - 5.0f;
        q[2] = b[0] - out * 4.0f; q[3] = b[1] + 1.0f;
        q[4] = b[2 * i]; q[5] = b[2 * i + 1];
        q[6] = b[2 * i + 4]; q[7] = b[2 * i + 5];
        curve(q, 4, 0, 5);
        g_poly(pt, np - 5, 0, LINE, 1.0f);
    }
    g_poly(b + 2 * i, nb - i, 0, LINE, 1.0f);
}

static f32 edge(f32 x) { return 190.0f - 0.075f * (x - 120.0f); }          /* where the keys begin */

/* an arm out over the keys, and its paw */
static SMALL void arm(int i, int dn, f32 hy)
{
    const Paw *p = &C.p[i];
    f32 s = i ? 1.0f : -1.0f, x = p->x.x, y = p->y.x, u = p->since, sx = 120.0f + s * 57.0f + C.lean.x, sy = edge(sx) - 24.0f + hy * 0.5f, q, b[6], dx, dy, r, l;
    int k;
    b[0] = sx; b[1] = sy;
    b[2] = (sx + x) * 0.5f + s * 5.0f; b[3] = (sy + y) * 0.5f - 3.0f;
    b[4] = x; b[5] = y;
    curve(b, 3, 0, 8);
    tube(16.5f, 14.0f, s);
    q = dn && u < 0.14f ? 1.0f + 0.2f * p->vel * (1.0f - u * (1.0f / 0.14f)) : 1.0f;
    g_mode(G_PAINT);
    g_ellipse(x, y, 18.0f * q, 15.5f / q, 0.0f, 0.0f);
    g_mode(G_MAX);
    g_ellipse(x, y, 18.0f * q, 15.5f / q, LINE, 1.0f);
    dx = sx - x; dy = sy - y;
    r = rsqrtf(dx * dx + dy * dy + 0.01f);
    l = 1.0f / r;
    dx *= r; dy *= r;
    if (l > 20.0f) {                             /* the arm runs into it: no line across */
        g_mode(G_PAINT);
        g_line(x + dx * 5.0f, y + dy * 5.0f, x + dx * minf(17.0f, l - 8.0f), y + dy * minf(17.0f, l - 8.0f), 23.0f, 0.0f);
        g_mode(G_MAX);
    }
    for (k = -1; k <= 1; k += 2) {               /* its toes */
        b[0] = x + ((f32)k * 6.5f - 1.5f * s) * q; b[1] = y + 5.0f / q;
        b[2] = b[0] - 1.6f * s; b[3] = y + 9.5f / q;
        b[4] = b[0] - 0.4f * s; b[5] = y + 14.0f / q;
        curve(b, 3, 0, 3);
        g_poly(pt, np, 0, 2.1f, 1.0f);
    }
    if (dn && u < 0.30f && p->vel > 0.25f) {     /* a shake */
        f32 g = u * (1.0f / 0.30f), w = 0.045f * (1.0f - 0.7f * g), c = i ? 0.0f : 0.5f, e = i ? 0.60f : 0.90f;
        for (k = 0; k < 2; k++) {
            f32 m = 25.0f + 6.5f * (f32)k + 3.0f * g;
            g_arc(x, y, m, c - w, c + w, 2.0f, 1.0f - 0.6f * g);
            if (l > 34.0f && dx * s > -0.3f)
                g_arc(x, y, m - 2.0f, e - w, e + w, 2.0f, 1.0f - 0.6f * g);
        }
    }
}

/* ---- what goes up at the sides ------------------------------------------------------- */
static SMALL void sides(f32 dt, f32 t)
{
    static const uint8_t *const KIND[3] = {CAT_NOTE, CAT_NOTES, CAT_HEART};
    static const f32 STAR[4][2] = {{19, 72}, {225, 62}, {30, 24}, {226, 24}};
    int i, busy = 0;
    Put p;
    C.calm[0] += dt;
    C.calm[1] += dt;
    for (i = 0; i < NFLOAT; i++) {
        f32 u = C.f[i].age, k;
        if (u >= 2.4f)
            continue;
        C.f[i].age = u + dt;
        busy |= 1 << (C.f[i].x > 120.0f);
        k = SIZE * (0.85f + 0.35f * C.f[i].vel) * (u < 0.22f ? 1.25f * sin_turns(u * (0.295f / 0.22f)) : 1.0f + 0.19f * maxf(0.0f, 0.34f - u));
        placed(&p, C.f[i].x + 4.0f * sin_turns(u * 0.45f), C.f[i].y - 20.0f * u, k, k, 0.03f * sin_turns(u * 0.7f + 0.2f));
        piece(&p, KIND[C.f[i].kind], 0.0f, 0.0f, 1.0f, minf(1.0f, (2.4f - u) * 1.8f));
    }
    for (i = 0; i < 4; i++) {                    /* and a few that twinkle, where there is room */
        f32 k = maxf(0.0f, sin_turns(t * (0.13f + 0.02f * (f32)i) + 0.27f * (f32)i));
        if (busy & 1 << (i & 1) || k < 0.12f)
            continue;
        placed(&p, STAR[i][0], STAR[i][1], SIZE * 1.15f * k, SIZE * 1.15f * k, 0.0f);
        piece(&p, CAT_SPARK, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

/* ---- the piano ----------------------------------------------------------------------- */
static SMALL int slot(int note)                  /* its place in half keys: a white one's middle is odd, a black one's even. 0..28 */
{
    static const uint8_t AT[12] = {1, 2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13};
    return AT[(note + 120) % 12] + (note < C.mid ? 0 : 14);
}

static SMALL void piano(f32 jy, uint32_t on)
{
    f32 q[8];
    int k;
    q[0] = -9.0f; q[1] = edge(-9.0f) - 9.0f + jy;
    q[2] = 249.0f; q[3] = edge(249.0f) - 9.0f + jy;
    q[4] = 249.0f; q[5] = 262.0f; q[6] = -9.0f; q[7] = 262.0f;
    g_mode(G_PAINT);
    g_fill(q, 4, 0.0f);
    g_mode(G_MAX);
    g_line(q[0], q[1], q[2], q[3], LINE, 1.0f);
    g_line(q[0], q[1] + 9.0f, q[2], q[3] + 9.0f, 1.9f, 1.0f);
    g_line(q[0], q[1] + 54.0f, q[2], q[3] + 54.0f, LINE, 1.0f);
    for (k = 0; k < 14; k++) {
        f32 x0 = (f32)k * KW, x1 = x0 + KW, y0 = edge(x0) + jy, y1 = edge(x1) + jy;
        int dn = (int)(on >> (2 * k + 1) & 1u), by = k && (on >> (2 * k - 1) & 1u);
        f32 h = dn ? 41.0f : 36.0f;
        if (dn) {
            q[0] = x0; q[1] = y0; q[2] = x1; q[3] = y1; q[4] = x1; q[5] = y1 + h; q[6] = x0; q[7] = y0 + h;
            g_fill(q, 4, 0.42f);
        }
        g_line(x0, y0 + h, x1, y1 + h, 1.9f, 1.0f);
        if (k)
            g_line(x0, y0, x0, y0 + (dn || by ? 41.0f : 36.0f), 1.9f, 1.0f);
    }
    for (k = 1; k < 14; k++) {
        f32 x = (f32)k * KW, y = edge(x) + jy;
        if (k % 7 == 3 || k % 7 == 0)
            continue;
        if (on >> 2 * k & 1u) {
            g_mode(G_PAINT);
            g_rect(x - 5.0f, y, 10.0f, 23.0f, 0.42f);
            g_mode(G_MAX);
            g_line(x - 5.0f, y, x - 5.0f, y + 23.0f, 1.9f, 1.0f);
            g_line(x + 5.0f, y, x + 5.0f, y + 23.0f, 1.9f, 1.0f);
            g_line(x - 5.0f, y + 23.0f, x + 5.0f, y + 23.0f, 1.9f, 1.0f);
        } else
            g_rect(x - 6.0f, y, 12.0f, 21.0f, 1.0f);
    }
}

/* ---- what it hears ------------------------------------------------------------------- */
static int busy(const Vis *vis, int w)           /* a key still held under this paw */
{
    int i;
    for (i = 0; i < NVOICE; i++)
        if (C.who[i] == w && vis->v[i].on && vis->v[i].gate)
            return 1;
    return 0;
}

static SMALL uint32_t hear(const Vis *vis, f32 dt)       /* the keys that are down, a bit a slot */
{
    int i, j, n[2] = {0, 0}, was = 0, sum = 0, all = 0, to[2];
    uint32_t on = 0;
    C.wide = 0;
    for (i = 0; i < 2; i++)
        C.p[i].since = minf(C.p[i].since + dt, 60.0f);
    for (i = 0; i < NVOICE; i++) {
        const VVoice *v = &vis->v[i];
        if (v->serial != C.ser[i]) {
            C.who[i] = -1;
            if (v->on && !vis->fresh)
                all++, sum += v->note;
        } else if (v->on && v->gate)
            was++;
    }
    if (all && !was) {                           /* nothing held, and it is far off: the keys shown are others */
        int m = sum / all;
        while (m < C.mid - 19 && C.mid > 12) C.mid -= 12;
        while (m >= C.mid + 19 && C.mid < 120) C.mid += 12;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != C.ser[i] && vis->v[i].on && !vis->fresh)
            n[vis->v[i].note >= C.mid]++;
    to[0] = 0; to[1] = 1;
    for (i = 0; i < 2; i++)                      /* one quick note after another: by turns */
        if (n[i] == 1 && !n[1 - i] && C.last == i && C.p[i].since > 0.05f && C.p[i].since < 0.34f && !busy(vis, 1 - i))
            to[i] = 1 - i;
    for (i = 0; i < 2; i++) {
        Paw *p = &C.p[to[i]];
        if (!n[i])
            continue;
        if (p->since > 0.05f || !p->n) {         /* (else the rest of a rolled chord) */
            p->sum = 0.0f;
            p->n = 0;
            p->vel = 0.0f;
            for (j = 0; j < NVOICE; j++)
                if (C.who[j] == to[i])
                    C.who[j] = -1;
        }
    }
    for (i = 0; i < NVOICE; i++) {
        const VVoice *v = &vis->v[i];
        if (v->serial != C.ser[i] && v->on && !vis->fresh) {
            f32 a = (f32)v->vel * (1.0f / 127.0f);
            Paw *p;
            j = to[v->note >= C.mid];
            p = &C.p[j];
            C.who[i] = (int8_t)j;
            C.last = j;
            p->sum += (f32)slot(v->note) * KW * 0.5f;
            p->n++;
            p->vel = maxf(p->vel, a);
            p->at = clampf(p->sum / (f32)p->n, 18.0f, 222.0f);
            p->since = 0.0f;
            C.loud = maxf(C.loud, a);
        }
        C.ser[i] = v->serial;
        if (v->on && v->gate)
            on |= 1u << slot(v->note), C.wide++;
    }
    for (i = 0; i < 2; i++)
        if (n[i]) {
            f32 a = C.p[to[i]].vel * C.p[to[i]].vel;
            C.jolt.v += 55.0f * a;
            C.hop.v -= 95.0f * a;
            C.nod.v += to[i] ? C.p[to[i]].vel : -C.p[to[i]].vel;
            if (C.calm[to[i]] > 1.45f) {
                j = C.nf++ % NFLOAT;
                C.calm[to[i]] = 0.0f;
                C.f[j].age = 0.0f;
                C.f[j].x = to[i] ? 223.0f : 18.0f;
                C.f[j].y = 88.0f;
                C.f[j].vel = C.p[to[i]].vel;
                C.f[j].kind = C.nf % 3 == 0 ? 2 : C.p[to[i]].vel > 0.62f;
            }
        }
    return on;
}

SMALL void cat_draw(const Vis *vis)
{
    f32 dt = minf(vis->dt, 0.05f), t = vis->t, jy, hy, ln, look, down, drop, w, since, open, q[10], sway = 0.4f + 1.2f * vis->k[2];
    int i, dn[2], up[2], idle;
    uint32_t on;
    Put p;
    if (!C.up) {
        C.up = 1;
        C.mid = 60;
        for (i = 0; i < 2; i++) {
            C.p[i].since = 9.0f;
            C.p[i].at = C.p[i].x.x = i ? 190.0f : 50.0f;
            C.p[i].y.x = 140.0f;
        }
        for (i = 0; i < NVOICE; i++)
            C.who[i] = -1;
        for (i = 0; i < NFLOAT; i++)
            C.f[i].age = 9.0f;
    }
    on = hear(vis, dt);
    C.loud *= exp2fx(-1.73f * dt);
    since = minf(C.p[0].since, C.p[1].since);
    idle = since > 1.0f && !on;
    C.chord = C.wide >= 3 ? minf(C.chord + dt, 9.0f) : 0.0f;
    dn[0] = C.p[0].since < 0.11f || busy(vis, 0);
    dn[1] = C.p[1].since < 0.11f || busy(vis, 1);
    C.jolt.v = clampf(C.jolt.v, -90.0f, 90.0f);
    C.hop.v = clampf(C.hop.v, -150.0f, 150.0f);
    C.nod.v = clampf(C.nod.v, -1.6f, 1.6f);
    jy = sp(&C.jolt, 0.0f, 5.0f, 0.35f, dt);
    hy = sp(&C.hop, 1.6f * sin_turns(t * 0.35f), 2.6f, 0.45f, dt);
    ln = sp(&C.lean, (f32)(dn[1] - dn[0]) * 4.0f + 2.0f * sway * sin_turns(t * 0.175f), 1.8f, 0.7f, dt);
    w = sp(&C.nod, 0.0f, 2.2f, 0.35f, dt);
    sp(&C.tilt, w * 0.7f + (f32)(dn[1] - dn[0]) * 0.045f + 0.045f * sway * sin_turns(t * 0.175f), 2.2f, 0.7f, dt);
    look = sp(&C.look, idle ? 0.0f : clampf((C.p[C.last].at - 120.0f) * (1.0f / 80.0f), -1.0f, 1.0f), 2.5f, 0.8f, dt) * 3.0f;
    down = idle ? 0.0f : 1.5f;
    for (i = 0; i < 2; i++) {
        Paw *f = &C.p[i];
        if (dn[i]) {
            f32 y = edge(f->at) + 12.0f + jy;
            if (f->since < 0.02f) {              /* there with the sound */
                f->x.x = f->at; f->x.v = 0.0f;
                f->y.x = y + 4.0f * f->vel; f->y.v = 0.0f;
            }
            sp(&f->x, f->at, 6.0f, 0.8f, dt);
            sp(&f->y, y, 7.0f, 0.5f, dt);
        } else {                                 /* back up, and then it waves */
            sp(&f->x, i ? 184.0f : 56.0f, 4.0f, 0.8f, dt);
            sp(&f->y, 140.0f, 2.8f, 0.7f, dt);
        }
        up[i] = !dn[i] && f->y.x < edge(f->x.x) - 4.0f;
    }

    /* the tail, always going */
    w = 5.0f * sway * sin_turns(t * 0.33f);
    drop = sp(&C.tail, up[1] ? 62.0f : 0.0f, 2.0f, 0.75f, dt);      /* (out of the way of a paw that waves) */
    q[0] = 204.0f; q[1] = 192.0f; q[2] = 212.0f; q[3] = 170.0f; q[4] = 213.0f + w * 0.4f; q[5] = 151.0f;
    q[6] = 217.0f + w; q[7] = 138.0f; q[8] = 226.0f + w * 1.3f; q[9] = 131.0f - w * 0.3f;
    for (i = 0; i < 5; i++)
        q[2 * i + 1] += drop;
    curve(q, 5, 0, 5);
    if (drop < 58.0f)
        tube(8.0f, 8.0f, 0.0f);
    sides(dt, t);
    for (i = 0; i < 2; i++)                      /* a paw that is up is behind its head and the piano */
        if (up[i]) {
            f32 s = i ? 1.0f : -1.0f, x = 120.0f + s * 63.0f + ln * 0.5f, k = sat((edge(x) - 4.0f - C.p[i].y.x) * (1.0f / 38.0f));
            placed(&p, x, edge(x) - 8.0f + (1.0f - k) * 40.0f + hy * 0.5f, -s * SIZE, SIZE, -s * (0.008f + 0.014f * sway * sin_turns(t * 0.62f + 0.3f * (f32)i)));
            piece(&p, CAT_WAVE, 0.0f, 0.0f, 1.0f, 1.0f);
        }
    placed(&p, 120.0f + ln, 150.0f + hy, SIZE * (1.0f + hy * 0.0025f), SIZE * (1.0f - hy * 0.0045f), C.tilt.x * (1.0f / H1_TAU));
    piece(&p, CAT_HEAD, 0.0f, 0.0f, 1.0f, 1.0f);
    piece(&p, CAT_CHEEKS, look * 0.7f, down, 0.60f, 1.0f);
    if (fractf(t * (1.0f / 3.7f)) < 0.035f || C.loud > 0.72f)
        piece(&p, CAT_HAPPY, look, down, 1.0f, 1.0f);
    else
        piece(&p, C.chord > 0.9f ? CAT_HEARTS : CAT_STARS, look, down, 0.42f, 1.0f);
    open = sat((C.loud - 0.34f) * 2.4f);
    if (open > 0.05f) {
        p.jaw = 0.35f + 0.75f * open;
        piece(&p, CAT_OPEN, look * 1.2f, down, 1.0f, 1.0f);
    } else
        piece(&p, CAT_SMILE, look * 1.2f, down, 1.0f, 1.0f);
    piano(jy, on);
    for (i = 0; i < 2; i++)
        if (!up[i])
            arm(i, dn[i], hy);
}
#else
typedef int cat_is_not_built;
#endif

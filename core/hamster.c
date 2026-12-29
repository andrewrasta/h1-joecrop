/* h1 - MOCHI's other picture, built with -DH1_HAMSTER: a hamster on roller skates, on a road that never ends.
 *
 * How hard the keys are struck is how fast it goes; the tune chooses what it does, one thing at a time:
 *   a step up, a step down      a hump, a dip in the road, which come in from the right
 *   a leap up                   a hop
 *   a long note                 backwards, or on one foot
 *   a chord                     a twirl, now and then
 *   anything else               from side to side
 *   a note struck really hard   the loop, and then not again for a while
 * MOTION is how much it sways.
 *
 * It is drawn from outlines (hamster_data.h, tools/mock/hamster_pack.py) with g_area. The road is a few pieces
 * (flat, a curve, the way into a loop, the loop, the way out), and where it is at any point is worked out. */
#ifdef H1_HAMSTER
#include "internal.h"
#include "hamster_data.h"

#define SIZE 0.73f               /* screen pixels to one of its units, seen from where the loop is seen */
#define NEAR 1.06f               /* and on the flat, a little closer */
#define ROAD 2.1f                /* how wide the flat is, to the loop's */
#define WX 19.0f                 /* from the loop's near edge to its far one */
#define WY (-18.0f)
#define LOOP_R 79.0f
#define LOOP_LEN (H1_TAU * LOOP_R)
#define LOOP_OFF 1.12f           /* it comes out this many widths behind where it went in */
#define TIES 54.0f               /* the road's cross lines */
#define REST 1.6f                /* seconds one thing it does has to itself */

enum { FLAT, CURVE, WAY_IN, LOOP, WAY_OUT };
enum { NOTHING, WEAVE, HUMP, DIP, HOP, TWIRL, BACKWARDS, ONE_FOOT, THE_LOOP };
enum { IDLE, ZOOM, COAST, LOOPING };
typedef struct Piece { uint8_t kind; f32 s, len, x, y, h; } Piece;       /* from s for len; it starts at x, y; h: a curve's, down */
typedef struct At { f32 x, y, th, w, eye; } At;                          /* eye: the level it is looked at from */
typedef struct Pose { const uint8_t *d; f32 turned, big, fx, fy; } Pose; /* fx, fy: its front skate, from what it stands on */
static const Pose POSE[4] = {{HAM_IDLE, 0.0f, 1.0f, 30.0f, -2.0f}, {HAM_ZOOM, -0.17f, 1.0f, 30.0f, 4.0f},
                             {HAM_COAST, -0.02f, 1.0f, 36.0f, -1.0f}, {HAM_LOOP, H1_PI, 1.05f, 34.0f, 0.0f}};
static const f32 LIDS[2][2][2] = {{{-5.0f, -119.5f}, {35.0f, -121.5f}}, {{34.6f, -112.0f}, {72.6f, -109.0f}}};

#define NPIECE 14
static struct {
    Piece p[NPIECE];
    int np;
    f32 busy;                    /* up to here the road has something on it */
    f32 s, v, want, power;       /* where it is, how fast it goes and is to go, and how hard it is being played */
    /* what is heard */
    uint32_t ser[NVOICE];
    f32 grp_t, avg, held_t, heard_t, loop_t, move_t, twirl_t, push_t;    /* seconds since each */
    int grp, grp_top, grp_vel, key, held, move, ask;
    f32 ask_v;
    uint8_t past[4];
    /* what it does */
    f32 weave_t, turned_t, foot_t, pose_t, wp, phi, goal, foot, h, vh, side, tilt, roll, sway, ax, sh, pop, popv;
    int back, on_foot, pose, up;
    f32 puff_t, tag_t, tag_y, tag_x, tag_s;
    int tag;
} R;

static f32 sinr(f32 a) { return sin_turns(a * (1.0f / H1_TAU)); }
static f32 cosr(f32 a) { return sin_turns(a * (1.0f / H1_TAU) + 0.25f); }

/* ---- the road -------------------------------------------------------------------------- */
static SMALL void piece(int kind, f32 len, f32 h)
{
    Piece *q = &R.p[R.np], *b = q - 1;
    q->kind = (uint8_t)kind;
    q->len = len;
    q->h = h;
    if (!R.np)
        q->s = q->x = q->y = 0.0f;
    else {
        q->s = b->s + b->len;
        q->x = b->x + (b->kind == LOOP ? WX * LOOP_OFF : b->len);
        q->y = b->y + (b->kind == LOOP ? WY * LOOP_OFF : 0.0f);
    }
    R.np++;
}

static SMALL void at(f32 s, At *o)
{
    const Piece *q;
    f32 d, u;
    int i = R.np - 1;
    while (i > 0 && s < R.p[i].s)
        i--;
    q = &R.p[i];
    d = s - q->s;
    u = d / q->len;
    o->x = q->x + d;
    o->y = o->eye = q->y;
    o->th = 0.0f;
    o->w = ROAD;
    if (q->kind == CURVE) {
        f32 y = q->h * (0.5f - 0.5f * cosr(H1_TAU * u)), m = q->h * H1_PI / q->len * sinr(H1_TAU * u);
        o->y += y;
        o->eye += 0.75f * y;
        o->th = m * (1.0f - m * m * (1.0f / 3.0f));
    } else if (q->kind == WAY_IN)
        o->w = lerpf(ROAD, 1.0f, smooth01(d * (1.0f / 90.0f)));
    else if (q->kind == WAY_OUT)
        o->w = lerpf(1.0f, ROAD, smooth01((d - 36.0f) * (1.0f / 114.0f)));
    else if (q->kind == LOOP) {
        f32 a = H1_TAU * u, e = smooth01(u) * LOOP_OFF;
        o->x = q->x + LOOP_R * sinr(a) + WX * e;
        o->y = q->y - LOOP_R * (1.0f - cosr(a)) + WY * e;
        o->eye = q->y + WY * e;
        o->th = -a;
        o->w = 1.0f;
    }
}

/* the loop nearest to where it is: 1 while it is in it, less on the way there and back; its middle at lx, ly */
static SMALL f32 loop_near(const Piece **l)
{
    f32 best = 0.0f;
    int i;
    *l = 0;
    for (i = 0; i < R.np; i++) {
        const Piece *q = &R.p[i];
        f32 b;
        if (q->kind != LOOP)
            continue;
        b = R.s < q->s ? 1.0f - (q->s - R.s) * (1.0f / 170.0f) : (R.s <= q->s + q->len ? 1.0f : 1.0f - (R.s - q->s - q->len) * (1.0f / 125.0f));
        if (!*l || b > best)
            best = b, *l = q;
    }
    return smooth01(best);
}

/* What is asked for goes on the end of the road, out of sight; what is far behind is taken up. */
static SMALL void road_make(void)
{
    Piece *q = &R.p[R.np - 1];
    if (R.ask && R.np < NPIECE - 5) {
        f32 end = maxf(R.s + 180.0f, q->s + 48.0f);
        q->len = end - q->s;                     /* (the last is a flat with no end to it) */
        if (R.ask == THE_LOOP) {
            piece(WAY_IN, 120.0f, 0.0f);
            piece(LOOP, LOOP_LEN, 0.0f);
            piece(WAY_OUT, 150.0f, 0.0f);
        } else if (R.ask == HUMP)
            piece(CURVE, 282.0f + 40.0f * R.ask_v, -26.0f - 20.0f * R.ask_v);
        else
            piece(CURVE, 283.0f + 44.0f * R.ask_v, 24.0f + 20.0f * R.ask_v);
        piece(FLAT, 1.0e6f, 0.0f);
        R.busy = R.p[R.np - 1].s;
        R.ask = NOTHING;
    }
    while (R.np > 1 && R.p[0].s + R.p[0].len < R.s - 700.0f) {
        int i;
        for (i = 1; i < R.np; i++)
            R.p[i - 1] = R.p[i];
        R.np--;
    }
    if (R.s > 6000.0f) {                         /* (and counted from nearer by, or the numbers would run out of places) */
        f32 y = R.p[R.np - 1].y;
        int i;
        for (i = 0; i < R.np; i++) {
            R.p[i].s -= TIES * 90.0f;
            R.p[i].x -= TIES * 90.0f;
            R.p[i].y -= y;
        }
        R.s -= TIES * 90.0f;
        R.busy -= TIES * 90.0f;
    }
}

static struct { f32 x, y, z; } cam;
static f32 sx(f32 x) { return (x - cam.x) * cam.z; }
static f32 sy(f32 y) { return (y - cam.y) * cam.z; }

static SMALL void tie(const At *a)
{
    f32 u = 0.2f * a->w, v = 0.94f * a->w;
    g_line(sx(a->x + u * WX), sy(a->y + u * WY), sx(a->x + v * WX), sy(a->y + v * WY), 1.5f, 0.42f);
}

/* the road from b back to a, so that what is nearer comes later; solid: it hides what is behind it */
static SMALL void road(f32 a, f32 b, int solid)
{
    int i;
    for (i = R.np - 1; i >= 0; i--) {
        const Piece *q = &R.p[i];
        f32 s0 = maxf(a, q->s), s1 = minf(b, q->s + q->len), by, s;
        At m, n;
        if (q->kind != LOOP) {                   /* only what is on the screen */
            s0 = maxf(s0, q->s + cam.x - 80.0f - q->x);
            s1 = minf(s1, q->s + cam.x + 250.0f - q->x);
        }
        if (s1 <= s0)
            continue;
        if (q->kind == FLAT)
            by = s1 - s0;
        else
            by = (s1 - s0) / (f32)(ifloor((s1 - s0) * (q->kind == LOOP ? 1.0f / 10.0f : 1.0f / 12.0f)) + 1);
        at(s1 - 0.001f, &n);
        for (s = s1 - by; s > s0 - 0.5f * by; s -= by, n = m) {
            f32 x0, y0, x1, y1, w0, w1, dx, dy, ex = 0.0f, ey = 0.0f;
            int top;
            at(s, &m);
            x0 = sx(m.x); y0 = sy(m.y);
            x1 = sx(n.x); y1 = sy(n.y);
            if (maxf(x0, x1) < -70.0f || minf(x0, x1) > 262.0f || minf(y0, y1) > 280.0f)
                continue;
            w0 = m.w * cam.z;
            w1 = n.w * cam.z;
            top = (x1 - x0) * WY - (y1 - y0) * WX < 0.0f;    /* the side that is skated on, or the one below */
            if (solid) {
                f32 q4[8], u;
                dx = x1 - x0; dy = y1 - y0;          /* a little over the next one: no seam between */
                u = 0.7f * rsqrtf(dx * dx + dy * dy + 0.01f);
                dx *= u; dy *= u;
                ex = 1.2f * dx; ey = 1.2f * dy;  /* (and the lines as much over it) */
                q4[0] = x0 - dx; q4[1] = y0 - dy;
                q4[2] = x1 + dx; q4[3] = y1 + dy;
                q4[4] = x1 + dx + w1 * WX; q4[5] = y1 + dy + w1 * WY;
                q4[6] = x0 - dx + w0 * WX; q4[7] = y0 - dy + w0 * WY;
                g_fill(q4, 4, top ? 0.0f : 0.17f);
            }
            if (top) {
                f32 c = (f32)ifloor((s + by) * (1.0f / TIES)) * TIES;
                for (; c >= s; c -= TIES) {
                    At o;
                    at(c, &o);
                    tie(&o);
                }
            }
            dx = 0.17f * cam.z;
            g_line(x0 + dx * WX, y0 + dx * WY, x1 + ex + dx * WX, y1 + ey + dx * WY, 1.4f, 0.78f);
            g_line(x0, y0, x1 + ex, y1 + ey, 2.4f, 1.0f);
            g_line(x0 + w0 * WX, y0 + w0 * WY, x1 + ex + w1 * WX, y1 + ey + w1 * WY, 2.4f, 1.0f);
        }
    }
}

/* ---- the hamster ------------------------------------------------------------------------ */
/* An outlined thing: its unit (ax, ay) at x, y on the screen, turned by rot, sx and sy across and up. shut: without its eyes; l: its ink */
typedef struct Put { f32 ax, ay, x, y, a, b, c, d; } Put;
static void put_set(Put *q, f32 ax, f32 ay, f32 x, f32 y, f32 rot, f32 kx, f32 ky)
{
    f32 c = cosr(rot), s = sinr(rot);
    q->ax = ax; q->ay = ay;
    q->x = x; q->y = y;
    q->a = c * kx; q->b = -s * ky;
    q->c = s * kx; q->d = c * ky;
}

static void put_outlines(const Put *q, const uint8_t *d, int shut, f32 l)
{
    int16_t *pt = g_area_pts();
    uint16_t end[56];
    f32 a = q->a * 4.0f, b = q->b * 4.0f, c = q->c * 4.0f, e = q->d * 4.0f;        /* quarters of a unit in, sixteenths of a pixel out */
    f32 x0 = (q->x - q->a * q->ax - q->b * q->ay) * 16.0f, y0 = (q->y - q->c * q->ax - q->d * q->ay) * 16.0f;
    int n = 0, loops = 0, now = HO_PAPER;
    for (;;) {
        int kind = imin(d[0], HO_INK + (d[0] == 255 ? 99 : 0)), eye = d[0] == HO_EYE, m, x, y, i;
        if (kind != now) {                       /* (they come sorted: the paper, the cheeks, then all the ink) */
            g_area(end, loops, now == HO_PAPER ? 0.0f : (now == HO_BLUSH ? 0.17f * l : l));
            if (d[0] == 255)
                return;
            n = loops = 0;
            now = kind;
        }
        m = d[1] | d[2] << 8;
        x = (int16_t)(d[3] | d[4] << 8);
        y = (int16_t)(d[5] | d[6] << 8);
        d += 7;
        if ((eye && shut) || n + m > AREA_N || loops >= 56) {
            d += 2 * (m - 1);
            continue;
        }
        for (i = 0; i < m; i++) {
            if (i) {
                x += (int8_t)d[0];
                y += (int8_t)d[1];
                d += 2;
            }
            pt[2 * n] = (int16_t)clampf(x0 + a * (f32)x + b * (f32)y, -16000.0f, 16000.0f);
            pt[2 * n + 1] = (int16_t)clampf(y0 + c * (f32)x + e * (f32)y, -16000.0f, 16000.0f);
            n++;
        }
        end[loops++] = (uint16_t)n;
    }
}

static SMALL void lids(const Put *q, int pose, f32 size)
{
    int i, j;
    for (i = 0; i < 2; i++) {
        f32 xy[12];
        for (j = 0; j < 6; j++) {
            f32 t = 0.04f + 0.084f * (f32)j, x = LIDS[pose][i][0] + 6.4f * sin_turns(t + 0.25f) - q->ax, y = LIDS[pose][i][1] + 4.6f * sin_turns(t) - q->ay;
            xy[2 * j] = q->x + q->a * x + q->b * y;
            xy[2 * j + 1] = q->y + q->c * x + q->d * y;
        }
        g_poly(xy, 6, 0, 3.4f * size, 1.0f);
    }
}

/* ---- what the music asks for -------------------------------------------------------------- */
static SMALL int say(int move)
{
    int i;
    for (i = 3; i > 0; i--)
        R.past[i] = R.past[i - 1];
    R.past[0] = (uint8_t)move;
    R.move_t = 0.0f;
    return R.move = move;
}

/* one note, or the top one of a chord */
static SMALL int tune(int key, f32 v, int chord)
{
    int step = R.key ? key - R.key : 0, clear = !R.ask && R.s > R.busy - 120.0f;
    R.key = R.held = key;
    R.held_t = 0.0f;
    if (clear && v >= 0.90f && R.loop_t > (v > R.avg + 0.06f ? 15.0f : 30.0f)) {        /* (always as loud: seldomer) */
        R.loop_t = 0.0f;
        return say(THE_LOOP);
    }
    if (R.move_t < REST)
        return NOTHING;
    if (chord && R.twirl_t > 8.0f) {
        R.twirl_t = 0.0f;
        return say(TWIRL);
    }
    if (step >= 5 && R.move != HOP)
        return say(HOP);
    if (v >= 0.48f && clear && step && R.move != HUMP && R.move != DIP)          /* (never two of them running) */
        return say(step > 0 ? HUMP : DIP);
    if (!step && R.move == WEAVE)                /* the same key over and over */
        return say(HOP);
    return say(WEAVE);
}

static SMALL int hear(const Vis *vis, f32 dt)
{
    int i, n = 0, top = 0, vel = 0, gate = 0, held = 0, what = NOTHING;
    for (i = 0; i < NVOICE; i++) {
        const VVoice *v = &vis->v[i];
        if (v->on && v->gate) {
            gate = imax(gate, v->note);
            held |= v->note == R.held;
        }
        if (v->on && v->serial != R.ser[i] && !vis->fresh) {
            n++;
            top = imax(top, v->note);
            vel = imax(vel, v->vel);
        }
        R.ser[i] = v->serial;
    }
    R.grp_t += dt; R.held_t += dt; R.heard_t += dt; R.loop_t += dt; R.move_t += dt; R.twirl_t += dt; R.push_t += dt;
    if (n) {
        f32 v = (f32)vel * (1.0f / 127.0f);
        R.heard_t = 0.0f;
        if (!R.grp) {                            /* the first of what may be a chord */
            R.grp_t = 0.0f;
            R.grp_top = R.grp_vel = 0;
            if (top >= gate) {                   /* it kicks off at once; what it does is settled when the chord is all in */
                R.push_t = 0.0f;
                R.v += 14.0f + 26.0f * v;
                R.popv -= 0.35f + 0.45f * v;
                if (v > 0.55f)
                    R.puff_t = 0.0f;
            }
        }
        R.grp += n;
        R.grp_top = imax(R.grp_top, top);
        R.grp_vel = imax(R.grp_vel, vel);
    }
    if (R.grp && R.grp_t > 0.045f) {
        f32 v = (f32)R.grp_vel * (1.0f / 127.0f);
        int lead = R.grp_top >= gate;            /* nothing held is above it: this is the tune */
        R.power = lerpf(R.power, v, lead ? 0.6f : 0.2f);
        R.want = 62.0f + 270.0f * sat((R.power - 0.34f) * (1.0f / 0.6f));
        if (lead) {
            f32 u = sat((f32)(R.grp_top - 36) * (1.0f / 48.0f));
            R.tag = v > 0.7f ? 2 : 1;
            R.tag_t = 0.0f;
            R.tag_x = 217.0f;
            R.tag_y = 112.0f - 78.0f * u;
            R.tag_s = 1.35f + 0.5f * v;
            what = tune(R.grp_top, v, R.grp >= 3);
        }
        R.avg += (v - R.avg) * 0.2f;
        R.grp = 0;
    } else if (R.held && !R.grp) {
        if (!held)
            R.held = 0;
        else if (R.held_t > 0.66f && R.move_t > REST && R.move != BACKWARDS && R.move != ONE_FOOT) {
            R.held = 0;
            what = say(R.past[0] == BACKWARDS || R.past[1] == BACKWARDS || R.past[2] == BACKWARDS || R.past[3] == BACKWARDS ? ONE_FOOT : BACKWARDS);
        }
    }
    R.up = gate != 0;                            /* something is held */
    return what;
}

static void leap(f32 high)
{
    if (R.h <= 0.0f) {
        R.vh = sqrtfx(2.0f * 430.0f * high);
        R.h = 0.01f;
        R.popv += 1.1f;
    }
}

static SMALL void begin(void)
{
    R.np = 0;
    piece(FLAT, 1.0e6f, 0.0f);
    R.s = 400.0f;
    R.busy = 0.0f;
    R.v = R.want = 46.0f;
    R.power = 0.3f;
    R.avg = 0.6f;
    R.side = 0.45f;
    R.ax = 80.0f;
    R.weave_t = R.turned_t = R.foot_t = R.pose_t = R.puff_t = R.tag_t = R.push_t = R.heard_t = R.twirl_t = R.move_t = 9.0f;
}

SMALL void hamster_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, b, on, quiet, goal, slide, turn, sg, fast, X, Y, size, ct, si, z, rot, sway, lean, k, dx, hx, was, up, q;
    const Piece *lp;
    const Pose *P;
    Put pt;
    At a;
    int what, inside, close, ahead, i, j, pose, shut;
    if (!R.np)
        begin();
    what = hear(vis, dt);
    b = loop_near(&lp);
    inside = lp && R.s >= lp->s && R.s <= lp->s + lp->len;
    close = lp && R.s > lp->s - 225.0f && R.s < lp->s + lp->len + 135.0f;
    ahead = R.p[R.np - 1].kind == FLAT && R.np > 3 && R.p[R.np - 3].kind == LOOP && R.s < R.p[R.np - 3].s;
    R.weave_t += dt; R.turned_t += dt; R.foot_t += dt; R.pose_t += dt; R.puff_t += dt; R.tag_t += dt;
    if (what == HUMP || what == DIP || what == THE_LOOP)
        R.ask = what, R.ask_v = R.power;
    else if (what == WEAVE)
        R.weave_t = 0.0f;
    else if (what && !close) {
        if (what == HOP)
            leap(16.0f + 20.0f * R.power);
        else if (what == TWIRL)
            R.goal += H1_TAU, leap(9.0f);
        else if (what == BACKWARDS && !R.back)
            R.back = 1, R.goal += H1_PI, R.turned_t = 0.0f;
        else if (what == ONE_FOOT && !R.back)
            R.on_foot = 1, R.foot_t = 0.0f;
    }
    if (R.back && (close || R.turned_t > (R.up ? 2.6f : 1.9f)))
        R.back = 0, R.goal += H1_PI;
    if (R.foot_t > 1.8f)
        R.on_foot = 0;

    /* how fast: as it was struck, less as it dies away; the hill does the rest */
    if (!R.up)
        R.want += (46.0f - R.want) * minf(1.0f, dt * 0.9f);
    at(R.s, &a);
    if (inside)                                  /* slower at the top, as anything would be */
        goal = sqrtfx(maxf(265.0f * 265.0f, 480.0f * 480.0f - 2.0f * 560.0f * (lp->y - a.y)));
    else {
        goal = ahead ? maxf(R.want, 400.0f) : R.want;
        if (R.h <= 0.0f)
            R.v += 170.0f * sinr(a.th) * dt;
    }
    R.v = clampf(R.v + (goal - R.v) * dt * (inside ? 9.0f : 1.3f), 38.0f, 520.0f);
    was = R.s;
    R.s += R.v * dt;
    for (i = 0; i < R.np; i++) {                 /* quick enough, and it leaves the top of a hump */
        f32 c = R.p[i].s + R.p[i].len * 0.5f;
        if (R.p[i].kind == CURVE && R.p[i].h < 0.0f && was < c && c <= R.s && R.v > 215.0f)
            leap(clampf((R.v - 170.0f) * 0.13f, 5.0f, 20.0f));
    }
    road_make();
    at(R.s, &a);
    b = loop_near(&lp);
    inside = lp && R.s >= lp->s && R.s <= lp->s + lp->len;

    /* where it is looked at from */
    cam.z = lerpf(NEAR, 1.0f, b);
    R.ax += (80.0f + 24.0f * sat((R.v - 60.0f) * (1.0f / 300.0f)) - R.ax) * dt * 2.5f;
    cam.x = a.x - (R.ax + R.sh) / cam.z;         /* (sh: so that its head stays in the picture) */
    cam.y = a.eye - 215.0f / cam.z - 0.5f * R.h;
    if (lp) {
        cam.x = lerpf(cam.x, lp->x + WX * 0.5f - 114.0f, b);
        cam.y = lerpf(cam.y, lp->y - 213.0f, b);
    }

    /* across the road, and round */
    on = 1.0f - sat((R.weave_t - 2.6f) * (1.0f / 0.9f));
    quiet = sat(R.heard_t - 1.5f);
    R.wp = fractf(R.wp + dt * lerpf(1.5f, 2.9f, on) * (1.0f / H1_TAU));
    goal = lerpf(0.45f + (0.46f * on + 0.16f * quiet * (1.0f - on)) * sin_turns(R.wp), 0.42f, b);
    slide = (goal - R.side) * minf(1.0f, dt * 6.0f);
    R.side += slide;
    slide /= dt;
    R.phi += clampf(R.goal - R.phi, 0.0f, dt * 9.5f);
    if (R.phi >= H1_TAU && R.goal >= H1_TAU)
        R.phi -= H1_TAU, R.goal -= H1_TAU;
    turn = cosr(R.phi);
    sg = turn < 0.0f ? -1.0f : 1.0f;
    turn = sg * maxf(absf(turn), 0.62f);
    if (R.h > 0.0f) {
        R.vh -= 430.0f * dt;
        R.h += R.vh * dt;
        if (R.h <= 0.0f)
            R.h = 0.0f, R.popv -= 1.5f;
    }
    R.foot += ((R.on_foot && R.h <= 0.0f ? 1.0f : 0.0f) - R.foot) * minf(1.0f, dt * 4.0f);

    g_mode(G_PAINT);
    road(R.s + 6.0f, R.s + 900.0f, b > 0.0f);
    road(inside ? R.s - 102.0f : R.s - 990.0f, R.s + 6.0f, b > 0.0f);

    /* the note it hears, behind it: never over its face */
    if (inside)
        R.tag = 0, R.puff_t = 9.0f;
    if (R.tag && R.tag_t < 1.15f) {
        f32 pop = minf(1.0f, R.tag_t * 8.0f) * (1.0f + 0.25f * exp2fx(-R.tag_t * 11.5f) * sinr(R.tag_t * 30.0f)) * R.tag_s;
        R.tag_x -= (6.0f + 0.05f * R.v) * dt;
        R.tag_y -= 8.0f * dt;
        put_set(&pt, 0.0f, 0.0f, R.tag_x + 3.0f * sinr(R.tag_t * 4.0f), R.tag_y, 0.16f * sinr(R.tag_t * 5.0f), pop, pop);
        put_outlines(&pt, R.tag == 2 ? HAM_NOTES : HAM_NOTE, 0, minf(1.0f, 3.5f * (1.15f - R.tag_t)));
    }

    k = R.side;
    X = sx(a.x + WX * a.w * k);
    Y = sy(a.y + WY * a.w * k);
    size = SIZE * cam.z * lerpf(1.0f - 0.17f * (k - 0.45f), 1.0f, b);
    ct = cosr(a.th);
    si = sinr(a.th);
    if (R.h > 2.0f) {                            /* its shadow stays on the road */
        int16_t *xy = g_area_pts();
        uint16_t end = 20;
        q = 40.0f * size * (1.0f - 0.006f * R.h);
        for (i = 0; i < 20; i++) {
            f32 u = q * sin_turns((f32)i * 0.05f + 0.25f), v = 5.5f * sin_turns((f32)i * 0.05f);
            xy[2 * i] = (int16_t)((X + u * ct - v * si) * 16.0f);
            xy[2 * i + 1] = (int16_t)((Y + u * si + v * ct) * 16.0f);
        }
        g_area(&end, 1, 0.30f);
    }
    if (R.puff_t < 0.55f) {                      /* the dust it kicks up */
        static const f32 O[4][2] = {{-0.7f, 0.1f}, {0.7f, 0.1f}, {0.0f, -0.5f}, {0.0f, 0.1f}};
        f32 l = 1.0f - R.puff_t * (1.0f / 0.55f), back = (30.0f + 0.25f * R.v) * R.puff_t;
        for (i = 0; i < 3; i++) {
            f32 r = (6.5f + 4.0f * R.power + 2.0f * (f32)i) * (0.6f + 1.3f * R.puff_t);
            f32 px = X + (-30.0f - 14.0f * (f32)i - back) * cam.z, py = Y - 8.0f - (i & 1 ? 8.0f : 0.0f) - 14.0f * R.puff_t;
            for (j = 0; j < 8; j++)
                g_disc(px + O[j & 3][0] * r, py + O[j & 3][1] * r, r * 0.75f + (j < 4 ? 1.2f : -1.0f), j < 4 ? l : 0.0f);
        }
    }
    fast = sat((R.v - 210.0f) * (1.0f / 170.0f));
    if (fast > 0.05f && !inside)
        for (i = 0; i < 3; i++) {
            f32 h = 40.0f + 28.0f * (f32)i, a0 = 66.0f - 5.0f * (f32)i + 5.0f * sinr(t * 40.0f + 2.0f * (f32)i), a1 = a0 + (18.0f + 20.0f * fast) * (1.0f - 0.2f * (f32)i);
            g_line(X - a0 * ct + h * si, Y - a0 * si - h * ct, X - a1 * ct + h * si, Y - a1 * si - h * ct, 2.4f, 0.25f + 0.65f * fast);
        }

    /* which of the four it is */
    if (inside)
        pose = R.s - lp->s < 78.0f ? ZOOM : LOOPING;
    else if (lp && R.s < lp->s && lp->s - R.s < 240.0f)
        pose = ZOOM;
    else if (R.h > 5.0f || R.back || R.on_foot || R.foot > 0.2f || R.phi < R.goal - 0.01f)
        pose = COAST;
    else if (R.push_t < 0.7f && R.power > 0.6f)
        pose = ZOOM;
    else if ((on > 0.3f || R.busy > R.s) && R.v > 60.0f)
        pose = COAST;
    else
        pose = R.v > 215.0f ? ZOOM : (R.v < 95.0f ? IDLE : COAST);
    if (pose != R.pose && (R.pose_t > 0.6f || inside || R.pose == LOOPING)) {
        R.pose = pose;
        R.pose_t = 0.0f;
        R.popv -= 0.35f;
    }
    P = &POSE[R.pose];
    spring_z(&R.pop, &R.popv, 0.0f, 21.4f, 0.20f, dt * 0.5f);
    spring_z(&R.pop, &R.popv, 0.0f, 21.4f, 0.20f, dt * 0.5f);
    z = clampf(R.pop, -0.17f, 0.15f);
    R.tilt += (0.8f * a.th - R.tilt) * minf(1.0f, dt * 11.0f);
    if (inside)
        R.tilt = 0.0f;
    R.roll = fractf(R.roll + (2.6f + R.v * (1.0f / 75.0f)) * dt * (1.0f / H1_TAU));
    sway = lerpf(0.040f, 0.022f, fast) * (0.3f + 1.4f * vis->k[2]) * sin_turns(R.roll);
    lean = -0.36f * clampf(slide * 0.32f, -0.45f, 0.45f) * (1.0f - b) - (R.back ? 0.07f : 0.0f);
    if (R.h > 0.0f)
        lean += 0.10f * clampf(-R.vh * (1.0f / 200.0f), -1.0f, 1.0f);
    size *= P->big;
    k = inside ? 0.0f : R.foot;
    dx = P->fx * k * size * turn;                /* on the front skate, the other in the air */
    up = R.h * cam.z;
    rot = (inside ? a.th : R.tilt) + sway + lean + 0.30f * k * sg + 0.02f * k * sinr(t * 4.0f);
    hx = X - R.sh + 0.55f * dx + rot * 112.0f * size;
    R.sh += ((inside ? 0.0f : clampf(hx, 66.0f, 172.0f) - hx) - R.sh) * minf(1.0f, dt * 8.0f);
    rot += P->turned * sg;
    put_set(&pt, P->fx * k, P->fy * k, X + 0.55f * dx * ct + (1.0f + up * 0.15f) * si, Y + dx * si - 1.0f - up, rot, size * turn * (1.0f - 0.6f * z), size * (1.0f + z));
    q = fractf(t * (1.0f / 6.2f)) * 6.2f;
    shut = R.pose <= ZOOM && (q < 0.13f || (q > 0.30f && q < 0.41f) || (q > 3.1f && q < 3.23f));
    put_outlines(&pt, P->d, shut, 1.0f);
    if (shut)
        lids(&pt, R.pose, size);
    if (inside)                                  /* the way in is nearer than it is */
        road(R.s - 990.0f, R.s - 102.0f, 1);
    g_mode(G_MAX);
}

#ifndef H1_DEVICE
int hamster_move(void) { return R.move_t == 0.0f ? R.move : NOTHING; }   /* (for tests: what it has just begun) */
#endif
#else
typedef int hamster_is_not_built;
#endif

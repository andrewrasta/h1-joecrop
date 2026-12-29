/* h1 - the 808's grid, after the machine: a drum is chosen, and sixteen keys are its steps.
 *
 *   black keys    the eleven drums: one is in hand (and heard, unless the beat runs). With HOME held: mute
 *   white keys    the sixteen steps of the drum in hand: on, and off again. With ENV held: an accent
 *   a step held   the four knobs are that step's alone: PITCH LEVEL CHANCE ROLL (several held: all of them)
 *   KNOB 1-4      the drum's sound, TUNE DECAY TONE LEVEL; EDIT turns to SLIDE DRIVE PUNCH PAN
 *   ALGORITHM     the beat, one of eight; running, the next one comes in as this one ends. With HOME held, a copy goes along
 *   OCT- OCT+     a step shorter, a step longer
 *   REC           what is hit on the black keys goes on the grid as it runs. Held: the drum's steps cleared
 *
 * The beat runs with PLAY, beside the loop or the steps and on the same clock, whatever instrument is in hand. Built with -DH1_808 only: it is not in h1 as it comes. */
#include "beat.h"
#ifdef H1_808

Beat beat;
static int full;
static const char *const NAME[NDRUM] = {"BD", "SD", "LT", "MT", "HT", "RS", "CP", "CB", "CY", "OH", "CH"};
static const uint8_t SOUND[NDRUM][NBSND] = {     /* TUNE DECAY TONE LEVEL  SLIDE DRIVE PUNCH PAN */
    {50, 45, 35, 85, 0, 20, 60, 50}, {50, 45, 60, 75, 0, 15, 50, 52}, {50, 50, 20, 75, 0, 10, 40, 40}, {50, 50, 20, 75, 0, 10, 40, 50},
    {50, 50, 20, 75, 0, 10, 40, 60}, {50, 40, 50, 60, 0, 30, 50, 60}, {50, 50, 50, 75, 0, 10, 50, 44}, {50, 50, 50, 55, 0, 10, 50, 35},
    {50, 50, 50, 50, 0, 0, 50, 62}, {50, 50, 50, 55, 0, 0, 50, 58}, {50, 40, 50, 55, 0, 0, 50, 58},
};
static const uint8_t WHITE[NBSTEP] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
static const uint8_t BLACK[NDRUM] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static const uint8_t LEVEL[4] = {0, 58, 100, 127};

/* ---- the grid --------------------------------------------------------------------------- */
static int blen(int b) { int n = beat.len[b & 7]; return n >= 1 && n <= NBSTEP ? n : NBSTEP; }
static int step_get(int b, int d, int s) { return beat.step[b][d][s >> 2] >> ((s & 3) * 2) & 3; }
static void step_set(int b, int d, int s, int v)
{
    uint8_t *p = &beat.step[b][d][s >> 2];
    *p = (uint8_t)((*p & ~(3u << ((s & 3) * 2))) | (uint32_t)v << ((s & 3) * 2));
}
/* a detail's three bytes: 11 bits of which step, 5 of pitch, 3 of chance, 2 of roll */
#define DKEY(b, d, s) ((uint32_t)(b) << 8 | (uint32_t)(d) << 4 | (uint32_t)(s))
static uint32_t det_raw(int i) { return (uint32_t)beat.det[i][0] | (uint32_t)beat.det[i][1] << 8 | (uint32_t)beat.det[i][2] << 16; }
static void det_put(int i, uint32_t x) { beat.det[i][0] = (uint8_t)x; beat.det[i][1] = (uint8_t)(x >> 8); beat.det[i][2] = (uint8_t)(x >> 16); }
static int ndet(void) { return imin(beat.ndet[0] | beat.ndet[1] << 8, NBDET); }
static void ndet_set(int n) { beat.ndet[0] = (uint8_t)n; beat.ndet[1] = (uint8_t)(n >> 8); }
static Det det_of(uint32_t x)
{
    Det t;
    t.pitch = (uint8_t)imin((int)(x >> 11 & 31u), 24);
    t.chance = (uint8_t)imin((int)(x >> 16 & 7u), 6);
    t.roll = (uint8_t)(x >> 19 & 3u);
    return t;
}
static Det det_get(int b, int d, int s)
{
    int i, n = ndet();
    for (i = 0; i < n; i++)
        if ((det_raw(i) & 0x7FFu) == DKEY(b, d, s))
            return det_of(det_raw(i));
    return det_of(12u << 11);
}
SMALL static void det_set(int b, int d, int s, Det t)
{
    uint32_t x = DKEY(b, d, s) | (uint32_t)t.pitch << 11 | (uint32_t)t.chance << 16 | (uint32_t)t.roll << 19;
    int i, n = ndet(), plain = t.pitch == 12 && !t.chance && !t.roll;
    for (i = 0; i < n && (det_raw(i) & 0x7FFu) != DKEY(b, d, s); i++)
        ;
    if (plain) {
        if (i < n) {
            det_put(i, det_raw(n - 1));
            ndet_set(n - 1);
        }
        return;
    }
    if (i == NBDET) {
        full = 1;
        return;
    }
    det_put(i, x);
    if (i == n)
        ndet_set(n + 1);
}
static void step_off(int b, int d, int s)
{
    static const Det none = {12, 0, 0};
    step_set(b, d, s, 0);
    det_set(b, d, s, none);
}
static int muted(int d) { return beat.mute[d >> 3] >> (d & 7) & 1; }

SMALL void beat_sounds(int drum)
{
    int d, i;
    for (d = 0; d < NDRUM; d++)
        for (i = 0; i < NBSND && (drum < 0 || drum == d); i++)
            beat.snd[d][i] = SOUND[d][i];
}
SMALL void beat_reset(void)
{
    uint8_t *p = (uint8_t *)&beat;
    uint32_t i;
    for (i = 0; i < sizeof beat; i++)
        p[i] = 0;
    beat_sounds(-1);
}
SMALL int beat_as_new(void)
{
    int d, i;
    for (d = 0; d < NDRUM; d++)
        for (i = 0; i < NBSND; i++)
            if (beat.snd[d][i] != SOUND[d][i])
                return 0;
    for (d = 0; d < NBEAT; d++)
        if (beat.len[d] && beat.len[d] != NBSTEP)
            return 0;
    return beat_empty() && !beat.mute[0] && !beat.mute[1];
}
SMALL void beat_tidy(void)
{
    int d, i, n = ndet();
    for (d = 0; d < NDRUM; d++)
        for (i = 0; i < NBSND; i++)
            if (beat.snd[d][i] > 100)
                beat.snd[d][i] = SOUND[d][i];
    for (d = 0; d < NBEAT; d++)
        if (beat.len[d] > NBSTEP)
            beat.len[d] = 0;
    beat.mute[1] &= 7;
    for (i = 0; i < n; ) {                       /* a detail of no step there is */
        uint32_t x = det_raw(i);
        if ((x >> 4 & 15u) >= NDRUM || !step_get((int)(x >> 8 & 7u), (int)(x >> 4 & 15u), (int)(x & 15u)))
            det_put(i, det_raw(--n));
        else
            i++;
    }
    ndet_set(n);
}
SMALL int beat_empty(void)
{
    const uint8_t *p = &beat.step[0][0][0];
    uint32_t i;
    for (i = 0; i < sizeof beat.step; i++)
        if (p[i])
            return 0;
    return 1;
}

/* ---- running it (the engine's block) ------------------------------------------------------ */
static volatile int on, pat, at;
static volatile f32 acc;
static f32 bar;
static uint32_t cnt, pass, dice = 0x808E17u;
static volatile uint32_t ahead;                  /* drums a hand struck just before their step: that step has been heard */
static struct { uint8_t n, vel, pitch; f32 t, every; } roll[NDRUM];

int beat_on(void) { return on; }
f32 beat_bar(void) { return bar; }
static int chosen(void) { return st.ip[INST_808].algo & 7; }
static f32 slen(uint32_t i)                      /* a sixteenth, with GLOBAL's SWING */
{
    f32 sw = (f32)st.glo[1] * 0.01f * 0.34f;
    return i & 1u ? 24.0f * (1.0f - sw) : 24.0f * (1.0f + sw);
}
static int chance(int c)
{
    static const uint8_t P[4] = {100, 75, 50, 25};
    if (c < 4)
        return !c || rng_f(&dice) * 100.0f < (f32)P[c];
    return c == 4 ? !(pass & 1u) : c == 5 ? (int)(pass & 1u) : !(pass & 3u);
}
static void fire(void)
{
    int d;
    for (d = 0; d < NDRUM; d++) {
        int v = step_get(pat, d, at);
        Det t;
        if (ahead >> d & 1u) {
            ahead &= ~(1u << d);
            continue;
        }
        if (!v || muted(d))
            continue;
        t = det_get(pat, d, at);
        if (!chance(t.chance))
            continue;
        roll[d].n = t.roll;
        roll[d].vel = LEVEL[v];
        roll[d].pitch = t.pitch;
        roll[d].t = roll[d].every = slen(cnt) / (f32)(t.roll + 1);
        eng_hit(d, LEVEL[v], t.pitch - 12);
    }
}
void beat_start(f32 t)
{
    int d;
    bar = t - (f32)ifloor(t / (f32)seq_bar_ticks()) * (f32)seq_bar_ticks();
    pat = chosen();
    at = 0;
    cnt = pass = 0;
    for (d = 0; d < NDRUM; d++)
        roll[d].n = 0;
    if (t > 48.0f * 4096.0f)
        t = bar;
    while (t >= slen(cnt)) {
        t -= slen(cnt++);
        if (++at >= blen(pat))
            at = 0, pass++;
    }
    acc = t;
    on = 1;
    if (t < 6.0f)
        fire();
}
void beat_stop(void) { on = 0; ahead = 0; at = 0; acc = 0.0f; }
void beat_tick(f32 dt)
{
    int d;
    f32 a;
    if (!on)
        return;
    bar += dt;
    if (bar >= (f32)seq_bar_ticks())
        bar -= (f32)seq_bar_ticks();
    for (d = 0; d < NDRUM; d++)
        if (roll[d].n && (roll[d].t -= dt) <= 0.0f) {
            roll[d].n--;
            roll[d].t += roll[d].every;
            eng_hit(d, roll[d].vel * 3 / 4 + 8, roll[d].pitch - 12);
        }
    a = acc + dt;
    while (a >= slen(cnt)) {
        int n = at + 1;
        a -= slen(cnt++);
        if (n >= blen(pat)) {                    /* round again, or on to the beat chosen meanwhile */
            n = 0;
            pass++;
            if (pat != chosen()) {
                pat = chosen();
                pass = 0;
            }
        }
        at = n;
        fire();
    }
    acc = a;
}

/* ---- the hand ----------------------------------------------------------------------------- */
static int drum, page2, rec;
static uint32_t edited;                          /* when the hand last changed anything */
static uint32_t down, was_on, used, ms, down_ms, seen[NVOICE];     /* the steps held; those that were on when pressed; those turned */
static f32 flash[NDRUM], kv[4];

int beat_settled(void) { return ms - edited > (on ? 8000u : 1000u); }
int beat_full(void) { int f = full; full = 0; return f; }
int beat_live(void) { return st.inst == INST_808; }
int beat_hand(void) { return drum; }
int beat_steps(void) { return blen(chosen()); }
const char *beat_drum(void) { return NAME[drum]; }
void beat_let_go(void) { down = 0; }
int beat_recording(void) { return rec; }
void beat_rec(void) { rec = !rec; }
void beat_page(void) { page2 = !page2; }

SMALL int beat_key(int key, int dn, int vel, uint32_t held)
{
    int i, b = chosen();
    edited = ms;
    for (i = 0; i < NDRUM; i++)
        if (BLACK[i] == key) {
            if (!dn)
                return 0;
            if (held >> H1_BTN_HOME & 1u) {
                beat.mute[i >> 3] ^= (uint8_t)(1u << (i & 7));
                return 1;
            }
            down = 0;
            drum = i;
            if (rec && on) {                     /* onto the nearest step: the one going, or the next */
                int late = acc > 12.0f, s = at + late;
                if (s >= blen(pat))
                    s = 0;
                if (!step_get(pat, i, s) || late) {
                    eng_post(EV_DRUM, i | (vel > 60) << 7);
                    if (late)
                        ahead |= 1u << i;
                }
                step_set(pat, i, s, vel > 118 && held >> H1_BTN_ENV & 1u ? 3 : vel < 50 ? 1 : 2);
                return 0;
            }
            if (!on)
                eng_post(EV_DRUM, i | (vel > 60) << 7);
            return 0;
        }
    for (i = 0; i < NBSTEP; i++)
        if (WHITE[i] == key) {
            uint32_t bit = 1u << i;
            if (dn) {
                if (i >= blen(b))
                    return 0;
                if (held >> H1_BTN_ENV & 1u) {
                    step_set(b, drum, i, step_get(b, drum, i) == 3 ? 2 : 3);
                    return 1;
                }
                if (!down)
                    down_ms = ms;
                down |= bit;
                used &= ~bit;
                was_on = step_get(b, drum, i) ? was_on | bit : was_on & ~bit;
                if (!(was_on & bit))
                    step_set(b, drum, i, 2);
            } else if (down & bit) {
                down &= ~bit;
                if ((was_on & bit) && !(used & bit) && ms - down_ms < 500u)
                    step_off(b, drum, i);
            }
        }
    return 0;
}

SMALL void beat_length(int d)
{
    int b = chosen();
    edited = ms;
    beat.len[b] = (uint8_t)iclamp(d ? blen(b) + d : NBSTEP, 1, NBSTEP);
}
SMALL void beat_clear(int all)
{
    int d, s;
    edited = ms;
    for (d = 0; d < NDRUM; d++)
        for (s = 0; s < NBSTEP && (all || d == drum); s++)
            step_off(chosen(), d, s);
}
SMALL int beat_copy(int dir)
{
    int a = chosen(), b = (a + dir) & 7, d, s;
    edited = ms;
    for (d = 0; d < NDRUM; d++)
        for (s = 0; s < NBSTEP; s++) {
            int v = step_get(a, d, s);
            step_set(b, d, s, v);
            det_set(b, d, s, v ? det_get(a, d, s) : det_of(12u << 11));
        }
    beat.len[b] = beat.len[a];
    return b;
}

static const char *const KN[2][4] = {{"TUNE", "DECAY", "TONE", "LEVEL"}, {"SLIDE", "DRIVE", "PUNCH", "PAN"}};
static const char *const KS[4] = {"PITCH", "LEVEL", "CHANCE", "ROLL"};
static const char *const T_LEV[3] = {"SOFT", "FULL", "ACCENT"};
static const char *const T_CH[7] = {"100%", "75%", "50%", "25%", "1:2", "2:2", "1:4"};
static const char *const T_ROLL[4] = {"X1", "X2", "X3", "X4"};
static const char *const T_PITCH[25] = {"-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1",
                                        "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"};
static int first(void) { int i = 0; while (i < NBSTEP - 1 && !(down >> i & 1u)) i++; return i; }

SMALL const char *beat_knob(int i, int *v, int *max, const char **text)
{
    *text = 0;
    if (down) {
        int b = chosen(), s = first();
        Det t = det_get(b, drum, s);
        switch (i) {
        case 0: *v = t.pitch; *max = 24; *text = T_PITCH[t.pitch]; break;
        case 1: *v = imax(step_get(b, drum, s), 1) - 1; *max = 2; *text = T_LEV[*v]; break;
        case 2: *v = t.chance; *max = 6; *text = T_CH[t.chance]; break;
        default: *v = t.roll; *max = 3; *text = T_ROLL[t.roll]; break;
        }
        return KS[i];
    }
    *v = beat.snd[drum][i + 4 * page2];
    *max = 100;
    return KN[page2][i];
}
SMALL void beat_turn(int i, int v)
{
    int s, b = chosen();
    edited = ms;
    if (!down) {
        beat.snd[drum][i + 4 * page2] = (uint8_t)iclamp(v, 0, 100);
        return;
    }
    for (s = 0; s < NBSTEP; s++)
        if (down >> s & 1u) {
            Det t = det_get(b, drum, s);
            if (i == 0) t.pitch = (uint8_t)iclamp(v, 0, 24);
            if (i == 1) step_set(b, drum, s, iclamp(v, 0, 2) + 1);
            if (i == 2) t.chance = (uint8_t)iclamp(v, 0, 6);
            if (i == 3) t.roll = (uint8_t)iclamp(v, 0, 3);
            if (i != 1)
                det_set(b, drum, s, t);
            used |= 1u << s;
        }
}

/* the white keys: the drum's steps, the one playing turned over. The black: the drum in hand, and what sounds (mid) */
SMALL uint32_t beat_leds(int lit)
{
    uint32_t m = 0;
    int i, b = chosen();
    if (!lit) {
        for (i = 0; i < NDRUM; i++)
            if (flash[i] > 0.35f && i != drum)
                m |= 1u << BLACK[i];
        return m;
    }
    for (i = 0; i < blen(b); i++)
        if (step_get(b, drum, i))
            m |= 1u << WHITE[i];
    if (on && pat == b)
        m ^= 1u << WHITE[at];
    return m | 1u << BLACK[drum];
}

SMALL void beat_frame(uint32_t now) { ms = now; if (!beat_live()) down = 0, rec = 0; }

/* ---- the picture: the grid ---------------------------------------------------------------- */
SMALL static void dial(f32 x, f32 y, f32 v, const char *name, const char *val, f32 lit)
{
    f32 a = 0.375f + 0.75f * v;
    g_arc(x, y, 12.5f, 0.375f, 1.125f, 2.0f, 0.22f);
    if (v > 0.01f)
        g_arc(x, y, 12.5f, 0.375f, a, 3.0f, 0.95f);
    g_line(x + 3.0f * cos_turns(a), y + 3.0f * sin_turns(a), x + 9.0f * cos_turns(a), y + 9.0f * sin_turns(a), 2.2f, 1.0f);
    g_text(x, y - 25.0f, name, 8.0f, 1.2f, 0.75f, 1);
    g_text(x, y + 13.0f, val, 9.0f, 1.4f, 0.8f + 0.2f * lit, 1);
}
static char *digits(char *d, int v)
{
    if (v >= 100) *d++ = (char)('0' + v / 100);
    if (v >= 10) *d++ = (char)('0' + v / 10 % 10);
    *d++ = (char)('0' + v % 10);
    *d = 0;
    return d;
}
#define GX 27.0f
#define GY 20.0f
#define CW 13.2f
#define CH_ 14.6f
SMALL void beat_draw(const Vis *vis)
{
    static Det dt[NDRUM][NBSTEP];                /* this beat's details, from one walk of the list */
    int b = chosen(), d, s, i, n = ndet(), len = blen(b), here = on && pat == b;
    char t[8];
    for (i = 0; i < NVOICE; i++)                 /* a drum struck lights its name */
        if (vis->v[i].on && vis->v[i].serial != seen[i]) {
            seen[i] = vis->v[i].serial;
            flash[eight_drum_of(vis->v[i].note)] = 1.0f;
        }
    for (d = 0; d < NDRUM; d++) {
        flash[d] *= exp2fx(-9.0f * vis->dt);
        for (s = 0; s < NBSTEP; s++)
            dt[d][s] = det_of(12u << 11);
    }
    for (i = 0; i < n; i++) {
        uint32_t x = det_raw(i);
        if ((int)(x >> 8 & 7u) == b && (x >> 4 & 15u) < NDRUM)
            dt[x >> 4 & 15u][x & 15u] = det_of(x);
    }
    /* the line at the top: the beat, the tempo, running or not */
    g_text(4.0f, 4.0f, "BEAT", 9.0f, 1.4f, 0.65f, 0);
    for (i = 0; i < NBEAT; i++) {
        f32 x = 44.0f + 12.0f * (f32)i, a = i == b ? 1.0f : 0.35f;
        if (i == b && on && pat != b)
            a = vis->beat < 0.5f ? 1.0f : 0.4f;  /* (chosen, and coming in when the one that plays has ended) */
        t[0] = (char)('1' + i);
        t[1] = 0;
        if (i == b) {
            g_rect(x - 5.0f, 2.0f, 10.0f, 13.0f, a);
            g_mode(G_PAINT);
        }
        g_text(x, 4.5f, t, 8.0f, 1.3f, i == b ? 0.0f : on && i == pat ? 1.0f : a, 1);
        g_mode(G_MAX);
    }
    digits(t, st.glo[0]);
    g_text(rec ? 213.0f : 224.0f, 4.0f, t, 9.0f, 1.4f, 0.8f, 2);
    if (on) {
        f32 tri[6] = {228.0f, 4.0f, 236.0f, 8.5f, 228.0f, 13.0f};
        g_fill(tri, 3, 1.0f);
    } else
        g_rect(228.5f, 5.0f, 7.0f, 7.0f, 0.4f);
    if (rec)
        g_disc(220.0f, 8.5f, 3.8f, vis->beat < 0.5f ? 1.0f : 0.55f);
    /* the drums, a row each */
    if (here)
        g_rect(GX + CW * (f32)at, GY, CW - 1.4f, CH_ * NDRUM - 1.4f, 0.30f);
    for (d = 0; d < NDRUM; d++) {
        f32 y = GY + CH_ * (f32)d, dim = muted(d) ? 0.3f : d == drum ? 1.0f : 0.78f;
        if (d == drum) {
            g_rect(1.0f, y - 0.5f, 22.0f, CH_ - 0.4f, 1.0f);
            g_mode(G_PAINT);
        }
        g_text(12.0f, y + 2.4f, NAME[d], 8.5f, 1.4f, d == drum ? 0.0f : muted(d) ? 0.25f : 0.55f + 0.45f * flash[d], 1);
        g_mode(G_MAX);
        if (muted(d))
            g_line(2.0f, y + 6.6f, 22.0f, y + 6.6f, 1.4f, 0.7f);
        for (s = 0; s < NBSTEP; s++) {
            f32 x = GX + CW * (f32)s, w = CW - 1.4f, h = CH_ - 1.4f, a;
            int v = step_get(b, d, s), k, hold = d == drum && (down >> s & 1u);
            if (s >= len) {
                g_rect(x + w * 0.5f - 0.5f, y + h * 0.5f - 0.5f, 1.0f, 1.0f, 0.25f);
                continue;
            }
            if (!v) {
                g_rect(x, y, w, h, (s >> 2 & 1 ? 0.07f : 0.12f) + (d == drum ? 0.07f : 0.0f));
                continue;
            }
            a = dim * (v == 1 ? 0.55f : v == 2 ? 0.8f : 1.0f);
            if (here && s == at)
                a = 1.0f;
            g_mode(G_PAINT);
            k = dt[d][s].roll + 1;               /* a roll: the step in as many slices */
            g_rect(x, y, w, h, 0.0f);
            for (i = 0; i < k; i++) {
                f32 ww = (w - (f32)(k - 1)) / (f32)k;
                g_rect(x + (f32)i * (ww + 1.0f), v == 1 ? y + 3.0f : y, ww, v == 1 ? h - 6.0f : h, a);
            }
            if (dt[d][s].chance)                 /* a chance: only its outline is sure */
                g_rect(x + 2.0f, y + 2.0f + (v == 1 ? 2.0f : 0.0f), w - 4.0f, h - 4.0f - (v == 1 ? 4.0f : 0.0f), 0.12f);
            if (dt[d][s].pitch != 12)            /* its own pitch: a notch, as high as it is */
                g_rect(x + 1.0f, y + (h - 2.4f) * (1.0f - (f32)dt[d][s].pitch * (1.0f / 24.0f)), w - 2.0f, 2.4f,
                       dt[d][s].chance ? 1.0f : 0.0f);
            g_mode(G_MAX);
            if (v == 3)                          /* an accent stands out of its row */
                g_rect(x, y - 1.2f, w, 1.4f, 1.0f);
            if (hold) {
                f32 q[8] = {x - 1.0f, y - 1.0f, x + w + 1.0f, y - 1.0f, x + w + 1.0f, y + h + 1.0f, x - 1.0f, y + h + 1.0f};
                g_poly(q, 4, 1, 2.0f, 1.0f);
            }
        }
    }
    /* the knobs: the drum's, or the step's that is held */
    g_line(0.0f, 183.0f, 240.0f, 183.0f, 1.0f, 0.3f);
    for (i = 0; i < 4; i++) {
        const char *tx, *nm;
        int v, max;
        f32 k;
        nm = beat_knob(i, &v, &max, &tx);
        if (!tx) {
            digits(t, v);
            tx = t;
        }
        k = (f32)v / (f32)max;
        kv[i] += (k - kv[i]) * (1.0f - exp2fx(-22.0f * vis->dt));
        dial(30.0f + 60.0f * (f32)i, 213.0f, kv[i], nm, tx, down ? 1.0f : 0.0f);
    }
}
#endif

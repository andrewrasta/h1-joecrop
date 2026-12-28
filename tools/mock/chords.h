/* h1 - the CHORDS mock-ups: the chords, the scripted performance and the chord names they share */
#pragma once
#include "../../core/gfx.h"

#define NCH 7
#define NV 4
#define BAR 2.4f

static const char *const ROOT[NCH] = {"C", "D", "E", "F", "G", "A", "B"};
static const char *const QUAL[NCH] = {"MAJ7", "m7", "m7", "MAJ7", "7", "m7", "m7-5"};
static const uint8_t PC[NCH][NV] = {{0, 4, 7, 11}, {2, 5, 9, 0}, {4, 7, 11, 2}, {5, 9, 0, 4}, {7, 11, 2, 5}, {9, 0, 4, 7}, {11, 2, 5, 9}};
/* how well one chord follows another, 0..9: common practice, by degree */
static const uint8_t FIT[NCH][NCH] = {
    {0, 6, 4, 8, 7, 8, 1}, {4, 0, 3, 3, 9, 3, 4}, {2, 3, 0, 7, 2, 9, 1}, {7, 6, 3, 0, 8, 3, 2},
    {9, 2, 3, 4, 0, 8, 1}, {3, 8, 4, 8, 5, 0, 1}, {8, 1, 6, 1, 2, 4, 0}};
/* the performance: when each chord is struck, and for how long it is held */
typedef struct Ev { f32 t, len; int ch; } Ev;
static const Ev EV[] = {{0.0f, 9.0f, 0}, {BAR, 9.0f, 5}, {2 * BAR, 9.0f, 1}, {3 * BAR, 9.0f, 4}, {4 * BAR, 9.0f, 0},
                        {5 * BAR, 9.0f, 3}, {6 * BAR, 9.0f, 6}, {7 * BAR, 9.0f, 2}, {8 * BAR, 9.0f, 5}};
#define NEV (int)(sizeof EV / sizeof EV[0])
static int notes[NEV][NV];

/* each note to the nearest one of the next chord, over every way of pairing them: the least movement in all */
static void lead(const int *from, int ch, int *to)
{
    int a, b, c, best = 1 << 20;
    for (a = 0; a < NV; a++)
        for (b = 0; b < NV; b++)
            for (c = 0; c < NV; c++) {
                int p[NV], n[NV], i, cost = 0;
                if (a == b || a == c || b == c)
                    continue;
                p[0] = a; p[1] = b; p[2] = c; p[3] = 6 - a - b - c;
                for (i = 0; i < NV; i++) {
                    int d = ((int)PC[ch][p[i]] - from[i] % 12 + 18) % 12 - 6;
                    n[i] = from[i] + d;
                    cost += d * d * 4 + (n[i] < 50 ? 60 : 0) + (n[i] > 77 ? 60 : 0);
                    if (i && n[i] - n[i - 1] < 2)
                        cost += 200;             /* (the strands do not cross, nor lie on each other) */
                }
                if (cost < best) {
                    best = cost;
                    for (i = 0; i < NV; i++)
                        to[i] = n[i];
                }
            }
}

/* the font has capitals only, and a minor chord wants its small m */
static f32 name_w(int ch, f32 size)
{
    const char *q = QUAL[ch];
    f32 w = g_text_w(ROOT[ch], size) + size * 0.2f, s = size * 0.5f;
    if (*q == 'm') { w += size * 0.62f; q++; }
    return w + (*q ? g_text_w(q, s) : 0.0f);
}
static void name(f32 x, f32 y, int ch, f32 size, f32 w, f32 a)       /* x: its middle, y: the top of the capital */
{
    const char *q = QUAL[ch];
    f32 s = size * 0.5f;
    x -= name_w(ch, size) * 0.5f;
    g_text(x, y, ROOT[ch], size, w, a, 0);
    x += g_text_w(ROOT[ch], size) + size * 0.2f;
    if (*q == 'm') {
        f32 b = y + size, t = b - size * 0.5f, u = size * 0.2f, c = size * 0.09f;
        f32 p[] = {x, b, x, t, x, t + c, x + c, t, x + u - c, t, x + u, t + c, x + u, b};
        f32 r[] = {x + u, t + c, x + u + c, t, x + 2 * u - c, t, x + 2 * u, t + c, x + 2 * u, b};
        g_poly(p, 7, 0, w, a);
        g_poly(r, 5, 0, w, a);
        x += size * 0.62f;
        q++;
    }
    g_text(x, y, q, s, w * 0.85f, a, 0);
}

static int ev_at(f32 t)
{
    int i = NEV - 1;
    while (i > 0 && EV[i].t > t)
        i--;
    return i;
}

static void top3(int ch, int *out)
{
    int i, j, k;
    for (k = 0; k < 3; k++) {
        out[k] = -1;
        for (i = 0; i < NCH; i++) {
            for (j = 0; j < k && out[j] != i; j++)
                ;
            if (j == k && i != ch && (out[k] < 0 || FIT[ch][i] > FIT[ch][out[k]]))
                out[k] = i;
        }
    }
}

static void play_through(void)                   /* the performance's notes, each chord led from the one before */
{
    int i;
    notes[0][0] = 52; notes[0][1] = 59; notes[0][2] = 67; notes[0][3] = 72;     /* E B G C, open */
    for (i = 1; i < NEV; i++)
        lead(notes[i - 1], EV[i].ch, notes[i]);
}

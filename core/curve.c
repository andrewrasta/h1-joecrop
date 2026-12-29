/* h1 - smooth curves and springs, for pictures of creatures (cat.c) */
#include "internal.h"
#include "gfx.h"
#include "curve.h"

int cv_n;

SMALL f32 sp(Sp *s, f32 to, f32 hz, f32 z, f32 dt)
{
    int i;
    for (i = 0; i < 4; i++)
        spring_z(&s->x, &s->v, to, hz * H1_TAU, z, dt * 0.25f);
    return s->x;
}

SMALL void cv_curve(const f32 *q, int n, int closed, int steps)
{
    int i, j, k, m = closed ? n : n - 1;
    cv_n = 0;
    for (i = 0; i < m; i++) {
        const f32 *g[4];
        for (j = 0; j < 4; j++)
            g[j] = &q[2 * (closed ? (i + j - 1 + n) % n : iclamp(i + j - 1, 0, n - 1))];
        for (k = 0; k < steps && cv_n < CV_NPT - 1; k++, cv_n++) {
            f32 u = (f32)k / (f32)steps;
            for (j = 0; j < 2; j++)
                cv_pt[2 * cv_n + j] = 0.5f * (2.0f * g[1][j] + (g[2][j] - g[0][j]) * u + (2.0f * g[0][j] - 5.0f * g[1][j] + 4.0f * g[2][j] - g[3][j]) * u * u
                                              + (3.0f * g[1][j] - g[0][j] - 3.0f * g[2][j] + g[3][j]) * u * u * u);
        }
    }
    if (!closed) {
        cv_pt[2 * cv_n] = q[2 * n - 2];
        cv_pt[2 * cv_n + 1] = q[2 * n - 1];
        cv_n++;
    }
}

SMALL void cv_inked(f32 a)
{
    int16_t *o = g_area_pts();
    uint16_t end = (uint16_t)cv_n;
    int i;
    for (i = 0; i < 2 * cv_n; i++)
        o[i] = (int16_t)(clampf(cv_pt[i], -400.0f, 700.0f) * 16.0f);
    g_mode(G_PAINT);
    g_area(&end, 1, a);
    g_mode(G_MAX);
}

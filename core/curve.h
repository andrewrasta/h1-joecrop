/* h1 - smooth curves and springs, for pictures of creatures (curve.c) */
#pragma once
#include "mathx.h"
#define CV_NPT 160
typedef struct Sp { f32 x, v; } Sp;
#define cv_pt h1_scratch                         /* the last curve's points (till something else draws), and how many */
extern int cv_n;
void cv_curve(const f32 *q, int n, int closed, int steps);      /* smoothly through every one of q's n points */
void cv_inked(f32 a);                            /* what is in cv_pt, filled over what is there (0: with nothing) */
f32 sp(Sp *s, f32 to, f32 hz, f32 z, f32 dt);    /* a spring, a frame on */

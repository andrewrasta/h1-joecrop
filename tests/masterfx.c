/* MASTER FX (FX pressed on its page): REVERB over the whole mix, the room's SIZE and DAMP, FILTER over everything; as
 * new it does nothing, a reset of one instrument leaves it, a reset of all takes it back, and it is saved. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"
static uint32_t ms; static int fails; static double en, hi, pk; static float hp;
#define CHECK(c, what) do { if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)
static void go(int n)
{
    static int32_t b[735 * 2]; int i;
    while (n--) {
        ms += 17; h1_render(b, 735); h1_frame(ms);
        for (i = 0; i < 735; i++) {
            float x = b[2 * i] / 8388608.0f, h = x - hp;
            hp = x; en += (double)x * x; hi += (double)h * h;
            if (fabsf(x) > pk) pk = fabsf(x);
        }
    }
}
static double energy(int n) { en = hi = pk = 0; go(n); return en; }
static void tap(int b) { h1_button(b, 1); go(1); h1_button(b, 0); go(2); }
static void hold(int b, int n) { h1_button(b, 1); go(n); h1_button(b, 0); go(2); }
static void shot(const char *dir, const char *n)
{
    char p[400]; FILE *f;
    if (!dir) return;
    snprintf(p, sizeof p, "%s/%s.pgm", dir, n);
    if ((f = fopen(p, "wb"))) { fprintf(f, "P5\n240 240\n255\n"); fwrite(h1_framebuffer(), 1, 57600, f); fclose(f); }
}
static void fresh(int inst)                       /* dry: no ECHO or SPACE of its own */
{
    h1_init(44100); go(2); h1_control_set(H1_ENC_PRESET, inst); go(30);
    st.ip[inst].fx[0] = st.ip[inst].fx[2] = 0;
}
static void master(void) { tap(H1_BTN_FX); tap(H1_BTN_FX); }
static double hit(void) { double e; h1_key_vel(9, 1, 110); e = energy(12); h1_key(9, 0); return e; }
static double tail60(double *bright)              /* seconds from a hit to 60 dB under its first tenth */
{
    double e0, e; int i;
    go(900); hit(); e0 = energy(6);
    for (i = 6; i < 900; i += 6) { e = energy(6); if (i == 30) *bright = hi / (en + 1e-20); if (e < e0 * 1e-6) break; }
    return i / 60.0;
}
/* BAND's drums and bass play on by themselves: its chord alone */
static void alone(int k) { if (k == I_BAND) KNOBS_NOW(k)[0] = KNOBS_NOW(k)[1] = 0; }
int main(int c, char **v)
{
    const char *dir = c > 1 ? v[1] : 0, *nm, *tx; int lo, top, i, k; double a, b, d, br[3], t[5]; uint32_t n; static uint8_t blob[sizeof(H1State)];
    /* getting there and back */
    fresh(0);
    tap(H1_BTN_FX); CHECK(h1_page() == PG_FX, "FX: its page"); go(30); shot(dir, "fx");
    tap(H1_BTN_FX); CHECK(h1_page() == PG_MASTER && (h1_button_leds() >> H1_BTN_FX & 1u), "again: MASTER FX, the button lit"); go(30); shot(dir, "new");
    h1_control(H1_ENC_K2, &lo, &top, &nm, &tx); CHECK(!strcmp(nm, "SIZE") && !strcmp(tx, "AUTO"), "SIZE as new: AUTO");
    tap(H1_BTN_FX); CHECK(h1_page() == PG_HOME, "and home");
    master(); tap(H1_BTN_HOME); CHECK(h1_page() == PG_HOME, "HOME closes it");
    master(); h1_encoder(H1_ENC_SELECT, 1); go(1); CHECK(h1_page() == PG_FX, "SELECT past it: FX");
    h1_encoder(H1_ENC_SELECT, -1); go(1); CHECK(h1_page() == PG_MASTER, "and back");
    /* REVERB: a dry instrument rings on, on all of them, and no louder than it can take */
    for (k = 0; k < NINST; k++) {
        fresh(k); st.ip[k].env[3] = 0; alone(k);
        go(120); a = hit(); go(60); b = energy(60);
        fresh(k); st.ip[k].env[3] = 0; alone(k); mfx[MFX_REVERB] = 60;
        go(120); a = hit(); go(60); d = energy(60);
        printf("%-7s a second after a note: dry %.2g, REVERB 60 %.2g\n", insts[k]->name, b, d);
        CHECK(d > b * 1.2 && d > 1e-6, "REVERB rings on over a dry instrument");
        CHECK(isfinite(d) && pk <= 1.0, "in range");
    }
    /* SIZE and DAMP */
    for (i = 0; i < 5; i++) {
        double x; fresh(4); st.ip[4].env[3] = 0; mfx[MFX_REVERB] = 60; mfx[MFX_SIZE] = (uint8_t)((int[]){0, 1, 33, 66, 100}[i]);
        t[i] = tail60(&x);
    }
    printf("tail to -60 dB: AUTO %.1f s, SIZE 1 %.1f s, 33 %.1f s, 66 %.1f s, 100 %.1f s\n", t[0], t[1], t[2], t[3], t[4]);
    CHECK(t[1] < t[2] && t[2] < t[3] && t[3] < t[4] && t[1] < 1.0 && t[4] > 3.0, "SIZE: a longer tail");
    for (i = 0; i < 3; i++) {
        fresh(4); st.ip[4].env[3] = 0; mfx[MFX_REVERB] = 60; mfx[MFX_SIZE] = 80; mfx[MFX_DAMP] = (uint8_t)(i * 50); d = tail60(&br[i]);
        printf("DAMP %d: tail %.1f s, brightness %.3g\n", i * 50, d, br[i]);
    }
    CHECK(br[0] > br[1] * 1.1 && br[1] > br[2] * 1.1, "DAMP: a darker one");
    /* the loudest there is: a chord, held, everything up */
    fresh(3); for (i = 0; i < 4; i++) mfx[i] = (uint8_t)((int[]){100, 100, 0, 50}[i]);
    for (i = 0; i < 8; i++) h1_key_vel(i * 3, 1, 127);
    a = energy(900); CHECK(isfinite(a) && pk <= 1.0, "everything up: in range"); printf("everything up, 8 notes for 15 s: peak %.2f\n", pk);
    for (i = 0; i < 8; i++) h1_key(i * 3, 0);
    go(1500); a = energy(60); CHECK(a < 1e-6, "and it dies away");
    /* FILTER, over the echo and the reverb too */
    for (i = 0; i < 3; i++) {
        fresh(4); mfx[MFX_REVERB] = 40; mfx[MFX_FILTER] = (uint8_t)((int[]){5, 50, 95}[i]); go(60);
        h1_key_vel(9, 1, 110); energy(60); br[i] = hi / en; h1_key(9, 0);
    }
    printf("FILTER -45, 0, +45: brightness %.3g %.3g %.3g\n", br[0], br[1], br[2]);
    CHECK(br[0] < br[1] * 0.7 && br[2] > br[1] * 1.3, "FILTER: darker below the middle, thinner above");
    /* saved, and what a reset takes */
    fresh(4); master();
    h1_control_set(H1_ENC_K1, 45); h1_control_set(H1_ENC_K2, 70); h1_control_set(H1_ENC_K3, 30); h1_control_set(H1_ENC_K4, 38); go(40); shot(dir, "set");
    CHECK(mfx[0] == 45 && mfx[1] == 70 && mfx[2] == 30 && mfx[3] == 38, "the four knobs");
    { const void *p = h1_state(&n); memcpy(blob, p, n); h1_init(44100); CHECK(!mfx[0] && !mfx[1] && mfx[2] == 50 && mfx[3] == 50, "as new");
      CHECK(h1_state_load(blob, n) == 0 && mfx[0] == 45 && mfx[1] == 70 && mfx[2] == 30 && mfx[3] == 38, "saved and read back"); }
    LIVE_PAN_AT = 40;
    for (i = 0; i < 5; i++) { h1_control_set(H1_ENC_PRESET, i); go(4); hold(H1_BTN_ENV, 150); }
    { const void *p = h1_state(&n); memcpy(blob, p, n); h1_state_load(blob, n); }
    CHECK(mfx[0] == 45 && mfx[1] == 70 && mfx[2] == 30 && mfx[3] == 38 && LIVE_PAN_AT == 40, "one instrument's reset leaves them, and LIVE's place");
    hold(H1_BTN_ENV, 260); CHECK(!mfx[0] && !mfx[1] && mfx[2] == 50 && mfx[3] == 50, "the reset of everything does not");
    for (i = 3; i < 5; i++) st.ip[i].mix[1] = st.ip[i].mix[2] = 0;
    { const void *p = h1_state(&n); memcpy(blob, p, n); mfx[0] = 9; h1_state_load(blob, n); CHECK(!mfx[0] && mfx[3] == 50, "a state from before there was one: as new"); }
    printf(fails ? "masterfx: %d FAILED\n" : "masterfx ok\n", fails); return fails != 0;
}

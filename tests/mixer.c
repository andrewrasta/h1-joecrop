/* The mixer (PLAY held): a layer's own level and place left to right, what is played live at its own, neither turning the
 * other; a take kept at the level it was played at; the knobs, pinned or held; and all of it saved. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"
static uint32_t ms; static int fails; static double el, er;
#define CHECK(c, what) do { if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)
static void go(int n)
{
    static int32_t b[735 * 2]; int i;
    while (n--) {
        ms += 17; h1_render(b, 735); h1_frame(ms);
        for (i = 0; i < 735; i++) { double l = b[2 * i] / 8388608.0, r = b[2 * i + 1] / 8388608.0; el += l * l; er += r * r; }
    }
}
static double energy(int n) { el = er = 0; go(n); return el + er; }
static void hold(int b, int n) { h1_button(b, 1); go(n); h1_button(b, 0); go(2); }
static void take(int inst, int k1, int k2)        /* two notes in a one-bar take */
{
    h1_control_set(H1_ENC_PRESET, inst); go(30);
    h1_button(H1_BTN_REC, 1); go(1); h1_button(H1_BTN_REC, 0); go(1);
    h1_key_vel(k1, 1, 100); go(20); h1_key(k1, 0); go(15); h1_key_vel(k2, 1, 100); go(20); h1_key(k2, 0); go(100);
}
static void shot(const char *dir, const char *n)
{
    char p[400]; FILE *f;
    if (!dir) return;
    snprintf(p, sizeof p, "%s/%s.pgm", dir, n);
    if ((f = fopen(p, "wb"))) { fprintf(f, "P5\n240 240\n255\n"); fwrite(h1_framebuffer(), 1, 57600, f); fclose(f); }
}
static const int W[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
int main(int c, char **v)
{
    const char *dir = c > 1 ? v[1] : 0, *nm, *tx; double a, b, r0; int i, k, lo, hi; uint32_t n; static uint8_t blob[sizeof(H1State)];
    static const int T[] = {0, 5, 8, 13, 14, 1};    /* with a post and without */
    for (k = 0; k < 6; k++) {
        int I = T[k];
        h1_init(44100); st.seq[1] = 0; go(4);
        take(I, 5, 12);
        CHECK(st.layer[0].part && !st.layer[0].open && st.layer[0].rsv[0] == 0, "a take, closed, at full");
        go(240); a = energy(720);
        /* the hand's level is not the layer's */
        h1_button(H1_BTN_EDIT, 1); h1_control_set(H1_ENC_SELECT, 0); h1_button(H1_BTN_EDIT, 0); go(240);
        b = energy(720);
        printf("%-7s loop %.3g, with LIVE at nothing %.3g", insts[I]->name, a, b);
        CHECK(b > a * 0.7 && b < a * 1.4, "LIVE at nothing: the loop of the same instrument is as loud");
        /* the layer's is not the hand's */
        st.layer[0].rsv[0] = 50; go(240); b = energy(720); printf(", at 50 %.3g", b);
        CHECK(b > a * 0.0625 * 0.4 && b < a * 0.0625 * 2.0, "the layer at 50: a sixteenth of the power");
        st.layer[0].rsv[0] = 100; go(240); b = energy(480); CHECK(b < a * 1e-5, "and at nothing, nothing");
        h1_button(H1_BTN_EDIT, 1); h1_control_set(H1_ENC_SELECT, 100); h1_button(H1_BTN_EDIT, 0); go(20);
        h1_key_vel(9, 1, 100); b = energy(60); h1_key(9, 0); printf(", the hand over it %.3g\n", b);
        CHECK(b > 0.01, "the hand is heard over a layer at nothing"); go(120);
        /* its place */
        st.layer[0].rsv[0] = 0; go(120); energy(480); r0 = el / er;
        st.layer[0].rsv[1] = LAY_PAN_BITS(-31); CHECK(LAY_PAN(&st.layer[0]) == -31, "a place kept"); go(60); energy(480);
        CHECK(el / er > r0 * 4, "a layer to the left is louder there");
        st.layer[0].rsv[1] = LAY_PAN_BITS(31); go(60); energy(480); CHECK(el / er < r0 / 4, "and to the right");
    }
    /* a take played quietly, and to a side, stays so */
    h1_init(44100); st.seq[1] = 0; go(4);
    h1_control_set(H1_ENC_PRESET, 8); go(30);
    h1_button(H1_BTN_PLAY, 1); go(20); shot(dir, "empty");
    CHECK(h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx) == 100 && !strcmp(nm, "VOLUME") && hi == 100, "PLAY held: KNOB 1 is LIVE's volume");
    i = KNOBS_NOW(8)[0];
    h1_control_set(H1_ENC_K1, 60); h1_control_set(H1_ENC_K2, 31 - 12); go(3);
    h1_control(H1_ENC_K2, &lo, &hi, &nm, &tx); CHECK(!strcmp(nm, "PAN") && !strcmp(tx, "L 39"), "KNOB 2 its place");
    CHECK(INST_VOL(8) == 60 && LIVE_PAN == -12 && KNOBS_NOW(8)[0] == i, "and the instrument's knobs stay put");
    h1_encoder(H1_ENC_K4, 5); go(1); h1_button(H1_BTN_PLAY, 0); go(4);
    h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx); CHECK(!strcmp(nm, insts[8]->knob[0]), "let go: they are the instrument's again");
    take(8, 5, 12);
    CHECK(st.layer[0].rsv[0] == 40 && LAY_PAN(&st.layer[0]) == -12, "a take keeps the level and the place it was played at");
    h1_button(H1_BTN_EDIT, 1); h1_control_set(H1_ENC_SELECT, 100); h1_button(H1_BTN_EDIT, 0); go(5);
    CHECK(st.layer[0].rsv[0] == 40, "and does not follow LIVE after");
    for (i = 0; i < 4; i++) take((int[]){1, 13, 14, 3}[i], 4 + i, 11 + i);
    /* pinned: two hands free */
    hold(H1_BTN_PLAY, 45); go(5);
    h1_key(W[1], 1); go(3); h1_encoder(H1_ENC_K1, -1); go(9); h1_encoder(H1_ENC_K1, -1); go(9); h1_control_set(H1_ENC_K2, 31 + 20); go(12); shot(dir, "layer");
    CHECK(st.layer[1].rsv[0] == 2 && LAY_PAN(&st.layer[1]) == 20 && !(st.layer[1].rsv[1] & 3), "pinned, a layer's key and the knobs: its own");
    h1_key(W[1], 0); go(3); CHECK(!(st.layer[1].rsv[1] & LAY_MUTE), "a key held for its knobs does not mute");
    h1_key(W[2], 1); go(2); h1_key(W[2], 0); go(20); CHECK((st.layer[2].rsv[1] & LAY_MUTE) != 0, "a tap still does"); shot(dir, "live");
    h1_key(W[1], 1); go(120); h1_control_set(H1_ENC_K3, 33); h1_key(W[1], 0); go(2); CHECK(!(st.layer[1].rsv[1] & 3) && lay_send[1][1] == 34, "held as long as it takes to reach a knob: no solo, no mute");
    go(30); for (i = 0; i < 2; i++) { h1_key(W[1], 1); go(4); h1_key(W[1], 0); go(4); } CHECK((st.layer[1].rsv[1] & 3) == LAY_SOLO && LAY_PAN(&st.layer[1]) == 20, "two taps solo, its place kept");
    go(30); k = st.layer[2].rsv[1] & 3; h1_key(W[0], 1); go(4); h1_key(W[0], 0); go(4); h1_key(W[2], 1); go(4); h1_key(W[2], 0); go(4);
    CHECK((st.layer[0].rsv[1] & 3) == LAY_MUTE && (st.layer[2].rsv[1] & 3) == (k ^ LAY_MUTE), "one tap on each of two: no solo"); st.layer[0].rsv[1] ^= LAY_MUTE; st.layer[2].rsv[1] ^= LAY_MUTE;
    h1_key(W[9], 1); go(3); h1_encoder(H1_ENC_K1, -4); go(3); h1_key(W[9], 0); go(2); CHECK(!st.layer[9].part && !st.layer[9].rsv[0], "a channel with nothing on it: nothing");
    for (i = 5; i < 16; i++) { st.layer[i] = st.layer[i % 5]; st.layer[i].rsv[0] = (uint8_t)(i * 6); st.layer[i].rsv[1] = LAY_PAN_BITS((i % 7 - 3) * 10); } go(30); shot(dir, "sixteen");
    h1_button(H1_BTN_HOME, 1); go(1); h1_button(H1_BTN_HOME, 0); go(2);
    h1_control(H1_ENC_K1, &lo, &hi, &nm, &tx); CHECK(strcmp(nm, "VOLUME") != 0, "HOME closes it");
    { const void *p = h1_state(&n); memcpy(blob, p, n); h1_init(44100); CHECK(LIVE_PAN == 0 && h1_state_load(blob, n) == 0, "saved");
      CHECK(LAY_PAN(&st.layer[1]) == 20 && (st.layer[1].rsv[1] & LAY_SOLO) && LIVE_PAN == -12 && st.layer[0].rsv[0] == 40, "and read back"); }
    printf(fails ? "mixer: %d FAILED\n" : "mixer ok\n", fails); return fails != 0;
}

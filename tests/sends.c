/* Each layer's own REVERB and ECHO (the mixer's KNOB 3 and 4): two layers on one instrument, one sent and the other not;
 * a take keeps what it was played with; saved with the loop, and a loop from before them. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../core/internal.h"
#include "../core/h1.h"
static uint32_t ms; static int fails;
#define CHECK(c, what) do { if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)
#define NF 300
static float (*out)[NF * 735 * 2];                /* (shared: each pass is a process of its own, from the same start) */
static void go(int n, float *to)
{
    static int32_t b[735 * 2]; int i;
    while (n--) { ms += 17; h1_render(b, 735); h1_frame(ms); if (to) for (i = 0; i < 1470; i++) *to++ = b[i] / 8388608.0f; }
}
static void tap(int b) { h1_button(b, 1); go(1, 0); h1_button(b, 0); go(1, 0); }
static void take(int k1, int k2)
{
    tap(H1_BTN_REC); h1_key_vel(k1, 1, 90); go(20, 0); h1_key(k1, 0); go(15, 0); h1_key_vel(k2, 1, 90); go(20, 0); h1_key(k2, 0); go(100, 0);
}
static double rms(const float *a, const float *b, const float *c, const float *d)     /* of (a - d) - (b - d) - (c - d), or of a - d */
{
    double e = 0; int i;
    for (i = 0; i < NF * 1470; i++) { double x = b ? (double)a[i] - b[i] - c[i] + d[i] : (double)a[i] - d[i]; e += x * x; }
    return sqrt(e / (NF * 1470));
}
static void shot(const char *dir, const char *n)
{
    char p[400]; FILE *f;
    if (!dir) return;
    snprintf(p, sizeof p, "%s/%s.pgm", dir, n);
    if ((f = fopen(p, "wb"))) { fprintf(f, "P5\n240 240\n255\n"); fwrite(h1_framebuffer(), 1, 57600, f); fclose(f); }
}
static void two(int inst, int a, int b, int w)    /* two layers of it, sent a and b of send w */
{
    h1_init(44100); st.seq[1] = 0; mfx[MFX_SIZE] = 50; go(4, 0);
    h1_control_set(H1_ENC_PRESET, inst); go(30, 0); st.ip[inst].fx[0] = st.ip[inst].fx[2] = 0; st.ip[inst].mix[IP_CUT] = 60;
    take(3, 10); h1_control_set(H1_ENC_K1, 70); take(8, 15); tap(H1_BTN_REC); go(140, 0);
    if (!st.layer[1].part || st.layer[1].open) { printf("no second layer\n"); _exit(1); }
    lay_send[0][w] = (uint8_t)(a + 1); lay_send[1][w] = (uint8_t)(b + 1);
}
int main(int c, char **v)
{
    const char *dir = c > 1 ? v[1] : 0, *nm, *tx; int k, w, i, lo, hi, post; uint32_t n, sn; static uint8_t blob[H1_LOOP_MAX + H1_SONG_MAX], old[sizeof blob], sb[sizeof(H1State)];
    static const int AB[4][2] = {{0, 0}, {80, 0}, {0, 80}, {80, 80}};
    static const int T[] = {4, 13, 7, 1, 14, 6};    /* without a post, and KOI, MOCHI, TWANG with one */
    out = mmap(0, 4 * sizeof *out, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
    for (k = 0; k < 6; k++)
        for (w = 0; w < 2; w++) {
            double a, b, both, off;
            for (i = 0; i < 4; i++) if (!fork()) { two(T[k], AB[i][0], AB[i][1], w); go(NF, out[i]); _exit(0); }
            for (i = 0; i < 4; i++) { int ex; wait(&ex); CHECK(ex == 0, "a pass"); }
            a = rms(out[1], 0, 0, out[0]); b = rms(out[2], 0, 0, out[0]); both = rms(out[3], 0, 0, out[0]);
            off = rms(out[3], out[1], out[2], out[0]);
            post = insts[T[k]]->post != 0;
            printf("%-7s %s: layer 1 %.2g, layer 2 %.2g, both %.2g, off by %.3f%%%s\n", insts[T[k]]->name, w ? "REVERB" : "ECHO  ", a, b, both, 100 * off / both, post ? " (a post)" : "");
            CHECK(a > 1e-6 && b > 1e-6, "each layer is sent by itself");
            CHECK(off < both * (post ? 0.35 : 0.02), "and one with the other is the two of them");
        }
    /* a take keeps what it was played with; the FX page is LIVE's from then on */
    h1_init(44100); st.seq[1] = 0; go(4, 0); h1_control_set(H1_ENC_PRESET, 8); go(30, 0);
    st.ip[8].fx[0] = 33; st.ip[8].fx[2] = 44;
    take(5, 12);
    CHECK(lay_fx(1, 8, 0) == 33 && lay_fx(1, 8, 1) == 44, "a take keeps its sends");
    st.ip[8].fx[0] = 5; st.ip[8].fx[2] = 6; CHECK(lay_fx(1, 8, 0) == 33 && lay_fx(1, 8, 1) == 44, "whatever is done to the instrument after");
    h1_button(H1_BTN_PLAY, 1); go(45, 0); h1_button(H1_BTN_PLAY, 0); go(3, 0);
    CHECK(h1_control(H1_ENC_K3, &lo, &hi, &nm, &tx) == 6 && !strcmp(nm, "REVERB") && hi == 100, "KNOB 3: LIVE's REVERB is SPACE");
    CHECK(h1_control(H1_ENC_K4, &lo, &hi, &nm, &tx) == 5 && !strcmp(nm, "ECHO"), "KNOB 4: its ECHO");
    h1_control_set(H1_ENC_K3, 20); h1_control_set(H1_ENC_K4, 25); CHECK(st.ip[8].fx[2] == 20 && st.ip[8].fx[0] == 25 && lay_fx(1, 8, 1) == 44, "and turned, its alone"); go(3, 0); shot(dir, "live");
    h1_key(0, 1); go(2, 0); h1_control_set(H1_ENC_K3, 70); h1_control_set(H1_ENC_K4, 10); go(12, 0); shot(dir, "layer"); h1_key(0, 0); go(2, 0);
    CHECK(lay_fx(1, 8, 1) == 70 && lay_fx(1, 8, 0) == 10 && st.ip[8].fx[2] == 20 && !(st.layer[0].rsv[1] & LAY_MUTE), "a layer's key held: that layer's");
    CHECK(h1_loop_dirty(), "and it is there to save"); tap(H1_BTN_HOME);
    /* saved, and a record from before */
    { const void *p = h1_loop(&n); memcpy(blob, p, n); p = h1_song(&sn); memcpy(blob + n, p, sn); p = h1_state(0); memcpy(sb, p, sizeof sb); }
    h1_init(44100); h1_state_load(sb, sizeof sb); memset(lay_send, 0, sizeof lay_send);
    CHECK(h1_loop_load(blob, n + sn) == 0 && lay_fx(1, 8, 1) == 70 && lay_fx(1, 8, 0) == 10, "saved and read back");
    memcpy(old, blob, n + sn - sizeof lay_send); old[n + 3] = '3';
    CHECK(h1_loop_load(old, n + sn - sizeof lay_send) == 0 && st.layer[0].part && !lay_send[0][0] && lay_fx(1, 8, 1) == 20 && lay_fx(1, 8, 0) == 25, "a loop from before them loads, and follows its instrument");
    CHECK(lay_len[0] != 0, "the rest of it there");
    old[n + 3] = '9'; CHECK(h1_loop_load(old, n + sn - sizeof lay_send) == 0 && !lay_len[0], "one of a kind to come: its notes alone");
    slot_take(0, 0); CHECK(!lay_send[0][0] && !lay_send[0][1], "an empty slot: none");
    printf(fails ? "sends: %d FAILED\n" : "sends ok\n", fails); return fails != 0;
}

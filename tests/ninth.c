/* LAVA's ninth algorithm, HOOVER, and what it took: an instrument may have nine algorithms, so a part
 * (an instrument and its algorithm, what a recorded note remembers) is counted, not packed in bits, the
 * state says how many instruments it was saved with. Run by tests/run_tests.sh: the core alone.
 *
 *   ALGORITHM     LAVA turns through nine, every other instrument through eight
 *   HOOVER        sounds, about as loud as LAVA's other algorithms
 *   slots         a state saved with fewer instruments: the ones after come up as new
 *   old saves     a state or a loop of another version is refused
 *   round trip    HOOVER, its knobs and a loop played on it come back from a save */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"

#define LAVA 7
#define MOCHI 14

static uint32_t ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static double energy;
static int32_t peak;
static void go(int msec)
{
    static int32_t out[512];
    int blocks = msec * 441 / 2560 + 1, i, j;
    for (i = 0; i < blocks; i++) {
        h1_render(out, 256);
        for (j = 0; j < 512; j += 2) {
            int32_t s = out[j], a = s < 0 ? -s : s;
            energy += (double)s * (double)s;
            if (a > peak) peak = a;
        }
        if (i % 3 == 0)
            h1_frame(ms += 17);
    }
}
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static void to(int inst, int algo) { h1_control_set(H1_ENC_PRESET, inst); h1_control_set(H1_ENC_ALGO, algo); }

static double phrase(int algo)                   /* the same notes on one of LAVA's algorithms: how loud */
{
    int k;
    h1_init(44100);
    to(LAVA, algo);
    go(200);
    energy = 0.0;
    peak = 0;
    for (k = 0; k < 4; k++) {
        h1_key(5 + k * 3, 1);
        go(350);
        h1_key(5 + k * 3, 0);
        go(80);
    }
    return energy;
}

static uint8_t blob[4096], lblob[H1_LOOP_MAX];

int main(void)
{
    const uint8_t *p;
    uint32_t size, lsize;
    int i, a;
    double e[NALGO], lo = 1e300, hi = 0.0;

    /* ---- ALGORITHM ---- */
    h1_init(44100);
    CHECK(NALGOS(LAVA) == 9 && !strcmp(insts[LAVA]->algo[8], "HOOVER"), "LAVA has nine algorithms, the ninth HOOVER");
    for (i = 0; i < NINST; i++)
        if (i != LAVA && i != MOCHI)
            CHECK(NALGOS(i) == (i == I_BAND ? NSTYLE : 8), "every other instrument has eight, but B-SIDE, which has its styles");
    CHECK(NALGOS(MOCHI) == 9 && !strcmp(insts[MOCHI]->algo[8], "GRAND"), "MOCHI has nine, the ninth GRAND");
    to(LAVA, 7);
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 8, "on LAVA ALGORITHM turns on from QUAKE to HOOVER");
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 0, "and from HOOVER round to MOLTEN");
    to(2, 7);
    h1_encoder(H1_ENC_ALGO, 1);
    CHECK(h1_algorithm() == 0, "on another instrument it goes round after the eighth");
    h1_control_set(H1_ENC_ALGO, 8);
    CHECK(h1_algorithm() == 7, "and cannot be set to a ninth");
    CHECK(1u + 15u * NALGO + 8u <= 255u && PART_INST(PART(13, 8)) == 13 && PART_ALGO(PART(13, 8)) == 8 && !PART_SOME(0),
          "a part fits sixteen instruments of nine in a byte, and 0 is none");
    CHECK(!part_ok(PART(2, 8)) && part_ok(PART(LAVA, 8)), "a ninth algorithm is a part only where there is one");

    /* ---- HOOVER sounds, as loud as the rest ---- */
    for (a = 0; a < NALGO; a++) {
        e[a] = phrase(a);
        if (a == 8)
            continue;
        if (e[a] < lo) lo = e[a];
        if (e[a] > hi) hi = e[a];
    }
    CHECK(peak > 400000, "HOOVER is heard");
    CHECK(e[8] > lo * 0.5 && e[8] < hi * 2.0, "and sits among LAVA's others, within 3 dB of their range");

    /* ---- HOOVER saved and back ---- */
    h1_init(44100);
    to(LAVA, 8);
    h1_midi(0xB0, 21, 127);                      /* HEAT */
    tap(H1_BTN_REC);
    h1_key(9, 1); go(150); h1_key(9, 0); go(150);
    tap(H1_BTN_REC);
    go(300);
    tap(H1_BTN_PLAY);
    go(100);
    p = (const uint8_t *)h1_state(&size);
    CHECK(size == sizeof(H1State), "the state's size");
    memcpy(blob, p, size);
    p = (const uint8_t *)h1_loop(&lsize);
    memcpy(lblob, p, lsize);
    h1_init(44100);
    CHECK(h1_state_load(blob + 0, size) == 0 && h1_loop_load(lblob, lsize) == 0, "both load again");
    lblob[4]--;
    ((H1State *)(void *)blob)->version--;
    CHECK(h1_state_load(blob, size) != 0 && h1_loop_load(lblob, lsize) != 0, "of the version before, neither");
    lblob[4]++;
    CHECK(h1_loop_load(lblob, lsize) == 0, "and the loop as it is, again");
    CHECK(h1_instrument() == LAVA && h1_algorithm() == 8 && st.knob[LAVA][8][1] == 100, "on HOOVER, its knobs where they were");
    p = (const uint8_t *)h1_loop(&lsize);
    {
        int n = 0, ok = 1;
        for (i = 12; i + 8 <= (int)lsize; i += 8, n++)
            ok &= p[i + 4] == PART(LAVA, 8) || p[i + 4] == 0;
        CHECK(n > 0 && ok, "and the loop's notes still on HOOVER");
    }
    energy = 0.0;
    tap(H1_BTN_PLAY);
    go(1500);
    CHECK(energy > 0.0, "and it plays");

    /* ---- a state saved with fewer instruments than there are now (as this one's will be once
     * instruments are added): the ones after come up as new, the rest as saved ---- */
    h1_init(44100);
    to(12, 2);
    h1_midi(0xB0, 21, 0);
    to(11, 4);
    h1_midi(0xB0, 22, 0);
    (void)h1_state(&size);
    memcpy(blob, h1_state(0), size);
    CHECK(size == 3344u, "a state is 3344 bytes");
    ((H1State *)(void *)blob)->ninst = 12;
    h1_init(44100);
    CHECK(h1_state_load(blob, size) == 0, "it loads");
    CHECK(st.knob[11][4][2] == 0 && h1_instrument() == 11 && h1_algorithm() == 4, "the twelve as saved");
    CHECK(st.ip[12].algo == 0 && !memcmp(st.knob[12][2], insts[12]->def.knob0, 4) && st.ink[12][0] == insts[12]->ink[0],
          "the thirteenth as new");
    CHECK(st.ninst == NINST, "and the count is now's");

    printf("ninth: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}

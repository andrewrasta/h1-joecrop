/* The 808 and its grid, through the panel: steps on and off, a step's own pitch, level, chance and roll, accents, mutes,
 * lengths, copies, the beat under another instrument's loop, live hits onto the grid, and all of it saved and read back. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "../core/beat.h"
#include "../core/h1.h"
static uint32_t ms; static int fails; static FILE *wav; static double peak;
static const int W[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, K[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
#define CHECK(c, what) do { if (!(c)) { fails++; printf("FAIL %s (line %d)\n", what, __LINE__); } } while (0)
static int hits[NDRUM]; static uint32_t was[NVOICE];
static void frames(int n)
{
    static int32_t b[735 * 2];
    while (n--) {
        int i, k;
        ms += 1000 / 60 + (ms % 3 == 0);
        for (k = 0; k < 735; k += 105) {
            h1_render(b, 105);
            for (i = 0; i < NVOICE; i++)
                if (voices[i].serial != was[i]) {
                    was[i] = voices[i].serial;
                    if (PART_INST(voices[i].part) == INST_808) hits[eight_drum_of(voices[i].note)]++;
                }
            for (i = 0; i < 210; i++) {
                double x = b[i] / 8388608.0;
                int16_t s = (int16_t)(fmax(-1, fmin(1, x)) * 32767);
                if (fabs(x) > peak) peak = fabs(x);
                if (wav) fwrite(&s, 2, 1, wav);
            }
        }
        h1_frame(ms);
    }
}
static void shot(const char *dir, const char *n)
{
    char p[400]; FILE *f;
    if (!dir) return;
    snprintf(p, sizeof p, "%s/%s.pgm", dir, n);
    if ((f = fopen(p, "wb"))) { fprintf(f, "P5\n240 240\n255\n"); fwrite(h1_framebuffer(), 1, 57600, f); fclose(f); }
}
static void tap(int k) { h1_key_vel(k, 1, 100); frames(2); h1_key(k, 0); frames(2); }
static void press(int b) { h1_button(b, 1); frames(2); h1_button(b, 0); frames(2); }
static void row(int d, const char *s) { int i; tap(K[d]); for (i = 0; s[i]; i++) if (s[i] != '.') { if (s[i] == 'X') h1_button(H1_BTN_ENV, 1); tap(W[i]); if (s[i] == 'X') { h1_button(H1_BTN_ENV, 0); frames(1); } } }
static int on_steps(int b, int d) { int s, n = 0; for (s = 0; s < 16; s++) n += (beat.step[b][d][s >> 2] >> ((s & 3) * 2) & 3) != 0; return n; }
static void zero(void) { memset(hits, 0, sizeof hits); }
int main(int c, char **v)
{
    const char *dir = c > 1 ? v[1] : 0;
    char p[400];
    static uint8_t loop[H1_LOOP_MAX + H1_SONG_MAX], keep[sizeof(Beat)];
    uint32_t n, sn, m;
    int i, k, x;
    h1_init(44100);
    h1_control_set(H1_ENC_PRESET, INST_808);
    frames(90);
    CHECK(!strcmp(h1_instrument_name(h1_instrument()), "808"), "the 808 is there");
    CHECK(beat_empty(), "it comes with no beat");
    /* the drums alone */
    for (i = 0; i < NDRUM; i++) {
        double was_pk;
        peak = 0; zero();
        if (dir) { snprintf(p, sizeof p, "%s/drum%02d.raw", dir, i); wav = fopen(p, "wb"); }
        h1_key_vel(K[i], 1, 110); frames(5); h1_key(K[i], 0); frames(85);
        if (wav) { fclose(wav); wav = 0; }
        was_pk = peak;
        CHECK(hits[i] == 1, "a black key is its drum, once");
        CHECK(was_pk > 0.05 && was_pk < 1.0, "a drum is heard, and not too loud");
        printf("%s peak %.2f\n", beat_drum(), was_pk);
        peak = 0; frames(200); peak = 0; frames(30);
        CHECK(peak < 0.003 && eng_voices() == 0, "a drum rings out and lets its voice go");
    }
    /* a beat */
    row(D_BD, "x.....x.x......."); row(D_SD, "....X.......X..."); row(D_CH, "x.x.x.x.x.x.x.x."); row(D_OH, "..............x."); row(D_CP, "............x..."); row(D_CB, "...x..x....x....");
    CHECK(on_steps(0, D_BD) == 3 && on_steps(0, D_SD) == 2 && on_steps(0, D_CH) == 8, "white keys write the drum in hand's steps");
    CHECK((beat.step[0][D_SD][1] & 3) == 3, "ENV and a step: an accent");
    tap(K[D_BD]); tap(W[8]); CHECK(on_steps(0, D_BD) == 2, "a step tapped again is off"); tap(W[8]);
    /* a step held: the knobs are its own */
    x = beat.snd[D_BD][S_TUNE];
    h1_key_vel(W[8], 1, 100); frames(3);
    h1_encoder(H1_ENC_K1, 1); frames(9); h1_encoder(H1_ENC_K1, 1); frames(9); h1_encoder(H1_ENC_K1, 1); frames(9); h1_encoder(H1_ENC_K4, 1); frames(9);
    shot(dir, "held");
    h1_key(W[8], 0); frames(3);
    CHECK(on_steps(0, D_BD) == 3, "a step held and turned stays on");
    CHECK(beat.snd[D_BD][S_TUNE] == x, "the drum's own knobs are left alone");
    CHECK(beat.ndet[0] == 1 && (beat.det[0][1] >> 3 & 31) == 15, "the step has its own pitch");
    tap(K[D_CH]); h1_key_vel(W[6], 1, 100); frames(2); h1_encoder(H1_ENC_K4, 1); frames(9); h1_encoder(H1_ENC_K4, 1); frames(3); h1_key(W[6], 0); frames(2);
    h1_key_vel(W[2], 1, 100); frames(2); h1_encoder(H1_ENC_K3, 2); frames(3); h1_key(W[2], 0); frames(2);
    /* it runs */
    st.glo[0] = 120; tap(K[D_SD]); zero();
    if (dir) { snprintf(p, sizeof p, "%s/beat.raw", dir); wav = fopen(p, "wb"); }
    press(H1_BTN_PLAY); CHECK(beat_on(), "PLAY runs the beat");
    frames(116 - 4); shot(dir, "run");
    CHECK(hits[D_BD] == 4 && hits[D_SD] == 2 && hits[D_CP] == 1 && hits[D_CB] == 3, "a bar has the hits that are written, the roll's second too");
    CHECK(hits[D_CH] >= 9 && hits[D_CH] <= 10, "a roll of three, a chance of a half");
    frames(120 * 3);
    if (wav) { fclose(wav); wav = 0; }
    /* HOME and a black key: mute */
    h1_button(H1_BTN_HOME, 1); frames(2); h1_key_vel(K[D_SD], 1, 100); frames(2); h1_key(K[D_SD], 0); h1_button(H1_BTN_HOME, 0); frames(4);
    CHECK(beat.mute[0] == 1 << D_SD && h1_page() == 0, "HOME and a drum: muted");
    zero(); frames(120); CHECK(hits[D_SD] == 0 && hits[D_BD] > 2, "a muted drum is not heard, the rest are"); shot(dir, "mute");
    h1_button(H1_BTN_HOME, 1); frames(2); h1_key_vel(K[D_SD], 1, 100); frames(2); h1_key(K[D_SD], 0); h1_button(H1_BTN_HOME, 0); frames(4);
    /* HOME and ALGORITHM: a copy in the next beat, which comes in when this one ends */
    h1_button(H1_BTN_HOME, 1); frames(2); h1_encoder(H1_ENC_ALGO, 1); frames(2); h1_button(H1_BTN_HOME, 0); frames(2);
    CHECK(h1_algorithm() == 1 && on_steps(1, D_CH) == 8 && !memcmp(beat.step[0], beat.step[1], sizeof beat.step[0]), "HOME and ALGORITHM: a copy");
    CHECK(beat.ndet[0] == 6, "with its steps' own pitches, chances and rolls");
    for (i = 0; i < 4; i++) { press(H1_BTN_OCTDN); }
    CHECK(beat_steps() == 12, "OCT-: a step shorter"); frames(130); zero(); frames(90 * 2);
    shot(dir, "twelve");
    CHECK(hits[D_SD] == 2, "a beat of twelve goes round in twelve");
    /* live: REC, and what is struck lands on the grid */
    h1_encoder(H1_ENC_ALGO, 1); frames(130); CHECK(h1_algorithm() == 2 && on_steps(2, D_LT) == 0, "a new beat is empty");
    press(H1_BTN_REC); CHECK(beat_recording(), "REC on the 808 is the grid's");
    zero(); for (i = 0; i < 4; i++) { h1_key_vel(K[D_LT], 1, 100); frames(3); h1_key(K[D_LT], 0); frames(27); }
    CHECK(on_steps(2, D_LT) == 4, "what is struck is written"); CHECK(hits[D_LT] == 4, "and heard once each");
    press(H1_BTN_REC);
    /* under another instrument's loop */
    h1_encoder(H1_ENC_ALGO, -2); frames(140);
    h1_control_set(H1_ENC_PRESET, 14); frames(4); CHECK(beat_on(), "it goes on under another instrument");
    CHECK(h1_loop_quiet() == 0, "nothing is stored while it runs");
    h1_button(H1_BTN_REC, 1); frames(2); h1_button(H1_BTN_REC, 0); frames(20);
    zero(); h1_key_vel(9, 1, 90); frames(40); h1_key(9, 0); frames(60); press(H1_BTN_REC); frames(30);
    { SeqInfo si; eng_seq_info(&si); CHECK(si.loop_state == LOOP_PLAY, "a loop recorded over it"); }
    zero(); frames(480); CHECK(hits[D_BD] >= 15 && hits[D_BD] <= 17 && hits[D_SD] == 8, "and the beat keeps its time under the loop");
    press(H1_BTN_PLAY); frames(4); { SeqInfo si; eng_seq_info(&si); CHECK(!beat_on() && si.loop_state == LOOP_IDLE, "PLAY stops both"); }
    press(H1_BTN_PLAY); frames(4); { SeqInfo si; eng_seq_info(&si); CHECK(beat_on() && si.loop_state == LOOP_PLAY, "and starts both"); }
    press(H1_BTN_PLAY); frames(200);
    /* saved, and read back; and a record from before there was one */
    CHECK(h1_loop_dirty(), "a beat is something to save");
    { const void *a = h1_loop(&n), *b; memcpy(loop, a, n); b = h1_song(&sn); memcpy(loop + n, b, sn); }
    CHECK(sn == H1_SONG_MAX, "the song's size"); memcpy(keep, &beat, sizeof beat);
    h1_loop_saved(); CHECK(!h1_loop_dirty(), "saved");
    /* as it runs, edits are saved together: a record of the flash's is not spent on each step */
    h1_control_set(H1_ENC_PRESET, INST_808); frames(3); press(H1_BTN_PLAY); h1_loop(&m); h1_song(&m); h1_loop_saved();
    for (i = x = 0; i < 16; i++) { tap(W[i]); frames(40); x += h1_loop_dirty(); }
    CHECK(x == 0, "steps tapped as it runs are not saved one by one"); frames(500); CHECK(h1_loop_dirty(), "but they are, once left alone");
    press(H1_BTN_PLAY); frames(120);
    beat_reset(); h1_song(&m); CHECK(m == H1_SONG_MAX - sizeof(Beat), "no beats: a record as short as before the 808");
    CHECK(h1_loop_load(loop, n + sn) == 0 && !memcmp(keep, &beat, sizeof beat), "read back as it was");
    m = n + sn - (uint32_t)sizeof(Beat); loop[n + 3] = 0x33;
    CHECK(h1_loop_load(loop, m) == 0 && beat_empty() && st.seq[0] == SEQ_LOOP, "a record from before the 808 loads, its beats empty");
    loop[n + 3] = 0x34;
    for (k = 0; k < 3000; k++) {                 /* whatever the bytes say, nothing breaks */
        for (i = 0; i < 40; i++) loop[n + sn - 1 - (uint32_t)(rand() % (int)sizeof(Beat))] = (uint8_t)rand();
        h1_loop_load(loop, n + sn);
    }
    h1_control_set(H1_ENC_PRESET, INST_808); frames(3); press(H1_BTN_PLAY); peak = 0; frames(400); CHECK(peak <= 1.0, "even a beat of nonsense plays");
    press(H1_BTN_PLAY);
    /* REC held: the drum's steps; held on and tapped: the beat */
    h1_button(H1_BTN_REC, 1); frames(60); h1_button(H1_BTN_REC, 0); frames(2); CHECK(on_steps(h1_algorithm(), D_LT) == 0, "REC held: the drum in hand's steps go");
    h1_button(H1_BTN_REC, 1); frames(200); h1_button(H1_BTN_REC, 0); frames(2); press(H1_BTN_REC);
    for (x = i = 0; i < NDRUM; i++) x += on_steps(h1_algorithm(), i);
    CHECK(x == 0, "and tapped again, the beat");
    printf(fails ? "beat: %d FAILED\n" : "beat ok\n", fails);
    return fails != 0;
}

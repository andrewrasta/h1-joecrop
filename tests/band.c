/* BAND (core/band.c), the instrument that is a whole band, on the core alone. Run by tests/run_tests.sh, in parts side by
 * side: band 0 is all but the styles, band 1..7 two styles each (13 in all).
 *
 *   a key    is a chord, and starts the drums and the bass; the bass is on each chord's root, there and then
 *   PLAY     stops them, with nothing left sounding, and starts them with BAND in hand; HOME held stops them too
 *   another  instrument in hand: they play on, and what is played there is that instrument's
 *   OCT      is the octave, with the records up as anywhere; DRUMS or BASS at 0 is that record off
 *   KEYS     the instrument the chords are on: they sound there, and are recorded and let go of as BAND's
 *   ringing  a chord let go of is not cut by the drums, nor by the fill of each eighth bar
 *   REC      the first chord is in the first bar, however it is struck against the metronome
 *   TEMPO    is the hand's alone: neither a chord nor a style changes it
 *   a take   has the chord's notes and no others, and brings the band along again: the right roots, strummed or
 *            through the ARP, under another instrument, from a slot; as its layer stands, not when it is muted
 *   steps    and MIDI: the chord is heard from its notes
 *   styles   every one, METER and BUSY: in time, nothing left on */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/internal.h"
#include "../core/h1.h"

static uint32_t frames, ms;
static int fails, checks;
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)
/* what the records strike, and when, since n was put to 0 */
static struct { uint32_t f; int note, inst; float amp; } lg[4096];
static int n;
static uint32_t ser[NVOICE];
static void go(int msec)
{
    static int32_t out[128];
    uint32_t end = frames + (uint32_t)msec * 441u / 10u;
    int i;
    while (frames < end) {
        h1_render(out, 32);
        frames += 32;
        for (i = 0; i < NVOICE; i++)
            if (voices[i].serial != ser[i]) {
                ser[i] = voices[i].serial;
                if (voices[i].seq == SEQ_BAND && n < 4096) {
                    lg[n].f = frames;
                    lg[n].note = voices[i].note;
                    lg[n].amp = voices[i].vamp;
                    lg[n++].inst = PART_INST(voices[i].part);
                }
            }
        if (frames / 750u != (frames - 32) / 750u)
            h1_frame(ms += 17);
    }
}
static void tap(int b) { h1_button(b, 1); go(40); h1_button(b, 0); go(40); }
static void hold(int b, int m) { h1_button(b, 1); go(m); h1_button(b, 0); go(40); }
static int count(int band, int gate)
{
    int i, k = 0;
    for (i = 0; i < NVOICE; i++)
        k += voices[i].stage && (!gate || voices[i].gate) && (voices[i].seq == SEQ_BAND) == band;
    return k;
}
static int bass_note(void)
{
    int i;
    for (i = 0; i < NVOICE; i++)
        if (voices[i].stage && voices[i].gate && voices[i].seq == SEQ_BAND && PART_INST(voices[i].part) != 4)
            return voices[i].note;
    return -1;
}
static int kinds(int bass) { int i, k = 0; for (i = 0; i < n; i++) k += (lg[i].inst != 4) == bass; return k; }
static float drum_amp(void) { int i; float a = 0; for (i = 0; i < n; i++) if (lg[i].inst == 4 && lg[i].amp > a) a = lg[i].amp; return a; }
static int bar_ms(void) { return 240000 / st.glo[0]; }
static void inst(int i) { h1_encoder(H1_ENC_PRESET, i - st.inst); go(150); }
static void fresh(void)
{
    h1_init(44100);
    go(30);
    inst(I_BAND);
    n = 0;
}
/* the bass's first note after each bar line, as pitch classes, for so many bars from the loop's start */
static int roots(int bars, int *pc)
{
    int b, i, k = 0;
    SeqInfo q;
    for (i = 0; i < 4000; i++) {
        f32 was;
        eng_seq_info(&q);
        was = q.lat;
        go(4);
        eng_seq_info(&q);
        if (q.lat < was - 0.5f)
            break;
    }
    for (b = 0; b < bars; b++) {
        go(bar_ms() / 8);
        pc[b] = bass_note() < 0 ? -1 : bass_note() % 12;
        k += pc[b] >= 0;
        go(bar_ms() - bar_ms() / 8);
    }
    return k;
}
/* C and then G, a bar each, into a two-bar loop */
static void take(void)
{
    SeqInfo q;
    int i;
    st.seq[1] = 1;
    tap(H1_BTN_REC);
    h1_key(7, 1);
    go(bar_ms() - 60);
    h1_key(7, 0);
    go(60);
    h1_key(14, 1);
    go(bar_ms() * 3 / 4);
    h1_key(14, 0);
    for (i = 0; i < 1000; i++) {
        eng_seq_info(&q);
        if (q.loop_state == LOOP_PLAY)
            break;
        go(5);
    }
    CHECK(q.loop_state == LOOP_PLAY, "the take closes");
}

static int on(int inst)                          /* the chord's voices held, on that instrument */
{
    int i, k = 0;
    for (i = 0; i < NVOICE; i++)
        k += voices[i].stage && voices[i].gate && voices[i].from && PART_INST(voices[i].part) == inst;
    return k;
}
/* a chord let go of rings on under the drums, the fill of every eighth bar too */
static void ringing(void)
{
    int s, b, i, lost = 0;
    for (s = 0; s < NSTYLE; s += 3) {
        fresh();
        st.glo[0] = 200;
        KNOBS_NOW(I_BAND)[3] = 100;
        h1_encoder(H1_ENC_ALGO, s);
        for (b = 0; b < 9; b++) {
            uint32_t was[NVOICE];
            h1_key(7, 1);
            go(200);
            h1_key(7, 0);
            for (i = 0; i < NVOICE; i++)
                was[i] = voices[i].stage && voices[i].from ? voices[i].serial : 0;
            go(bar_ms() - 200);
            for (i = 0; i < NVOICE; i++)
                lost += was[i] && voices[i].serial != was[i];
        }
    }
    CHECK(!lost, "the drums leave a chord that rings on alone");
}
static void keys(void)
{
    int i, seen = 0, ok = 1;
    uint8_t *k = &KNOBS_NOW(I_BAND)[2], was = *k;
    CHECK(was == 0 && band_keys(0) == 14, "KEYS comes on MOCHI");
    for (i = 0; i < 12; i++) {
        int in;
        *k = (uint8_t)((i * 100 + 50) / 12);
        in = band_keys(0);
        seen |= 1 << in;
        h1_key(7, 1);
        go(200);
        ok &= on(in) == 4 && (eng_band_heard(0) - 1) % 12 == 0;
        *k = (uint8_t)(((i + 1) % 12 * 100 + 50) / 12);     /* turned under it: let go of all the same */
        h1_key(7, 0);
        go(30);
        ok &= on(in) == 0;
    }
    CHECK(ok, "a chord is on the instrument KEYS says, and is let go of there");
    CHECK(seen == 0x4FEF, "all of them but the drums");
    *k = 0;
    for (i = seen = 0, ok = 1; i < 24; i++) {    /* a click is the next one, however fast, and it goes round */
        int from = band_keys(0);
        h1_encoder(H1_ENC_K1 + 2, 1);
        ok &= band_keys(0) != from;
        if (i < 12)
            seen |= 1 << band_keys(0);
        h1_encoder(H1_ENC_K1 + 2, -1);
        ok &= band_keys(0) == from;
        h1_encoder(H1_ENC_K1 + 2, 1);
        go(i & 1 ? 5 : 300);
    }
    CHECK(ok && seen == 0x4FEF && band_keys(0) == 14, "a click of KNOB 3 is the next instrument");
    *k = 100;
    h1_encoder(H1_ENC_K1 + 2, 1);
    CHECK(band_keys(0) == 14, "from the top of the knob too");
    *k = 10;
    CHECK(band_keys(0) == 0 && page_value(PG_ENV, 0) == &st.ip[0].env[0] && page_value(PG_ARP, 0) == &st.ip[I_BAND].arp[0], "ENV, LFO and FX are that instrument's, the ARP its own");
    i = st.ip[I_BAND].algo;
    h1_encoder(H1_ENC_ALGO, 9 - i);
    CHECK(KNOBS_NOW(I_BAND)[2] == 10, "a style leaves the knobs");
    h1_encoder(H1_ENC_ALGO, i - 9);
    *k = was;
}
/* four chords, a bar each, the first so many ticks from the metronome's bar line, with the band on already or not */
static void offbeat(int running, int ticks)
{
    static const int K[4] = {7, 12, 14, 11}, PC[4] = {0, 5, 7, 4};
    SeqInfo q;
    int i, pc[4], ms_t, bar;
    fresh();
    bar = bar_ms();
    ms_t = bar * ticks / 384;
    if (running) {
        h1_key(7, 1);
        go(100);
        h1_key(7, 0);
        go(bar * 2 - 100);
    }
    tap(H1_BTN_REC);
    go(bar - 80 + ms_t);
    for (i = 0; i < 4; i++) {
        h1_key(K[i], 1);
        go(bar * 3 / 4);
        h1_key(K[i], 0);
        go(i < 3 ? bar - bar * 3 / 4 : bar / 5);
    }
    tap(H1_BTN_REC);
    go(bar / 4);
    eng_seq_info(&q);
    CHECK(q.loop_state == LOOP_PLAY && (int)(q.lbars + 0.5f) == 4, "REC: four chords are four bars");
    tap(H1_BTN_PLAY);
    go(200);
    n = 0;
    tap(H1_BTN_PLAY);
    go(60);
    CHECK(count(0, 1) == 4 && kinds(1) && kinds(0), "with the first of them at the start, and the drums and the bass");
    if (!running) {
        CHECK(roots(4, pc) == 4 && pc[0] == PC[0] && pc[1] == PC[1] && pc[2] == PC[2] && pc[3] == PC[3], "and each in its bar");
    }
}

static void played(void)
{
    int bar, i;
    fresh();
    CHECK(st.inst == I_BAND && !strcmp(insts[st.inst]->name, "B-SIDE") && NALGOS(I_BAND) == 13 && !strcmp(h1_algo_name(I_BAND, 12), "COUNTRY"), "after MOCHI on the wheel, thirteen styles");
    CHECK(chords_live() && !chords_on() && !chords_view(), "its keys are chords, with CHORDS off, and the records are up");
    go(500);
    CHECK(!band_running() && !n && st.glo[0] == 112, "it waits for one");
    h1_key(7, 1);                                /* C */
    go(20);
    bar = bar_ms();
    CHECK(st.glo[0] == 112, "the tempo is left where it was");
    CHECK(band_running() && bass_note() == 36, "a chord starts it: C, and the bass on C");
    CHECK(n >= 2 && lg[n - 1].f - lg[0].f <= 64, "the kick and the bass at once");
    go(300);
    CHECK(count(0, 1) == 4, "the chord has its four notes");
    h1_key(7, 0);
    h1_key(11, 1);                               /* E */
    go(20);
    CHECK(bass_note() == 28, "another chord: the bass goes over at once");
    h1_key(11, 0);
    h1_key(14, 1);
    go(bar);
    for (i = n - 1; i > 0 && lg[i].inst == 4; i--)
        ;
    CHECK(lg[i].note == 31 || lg[i].note == 38 || lg[i].note == 43, "and stays with it: G, its fifth, its octave");
    h1_key(14, 0);
    n = 0;
    go(bar * 2);
    CHECK(n > 20 && count(0, 1) == 0, "the chord let go, they play on");

    /* another instrument in hand */
    inst(0);
    n = 0;
    h1_key(7, 1);
    go(bar);
    CHECK(n > 8 && band_running(), "another instrument: they play on");
    CHECK(count(0, 1) == 1 && bass_note() % 12 != 0, "where a key is a note of that one's, and the bass doesn't follow it");
    h1_key(7, 0);
    tap(H1_BTN_PLAY);
    CHECK(!band_running() && !count(1, 1), "PLAY stops them from there, and nothing hangs");
    n = 0;
    tap(H1_BTN_PLAY);
    go(300);
    CHECK(n && band_running(), "and PLAY again brings them back");
    tap(H1_BTN_PLAY);
    inst(I_BAND);
    tap(H1_BTN_PLAY);
    go(50);
    CHECK(band_running(), "with BAND in hand too, on the last chord");
    hold(H1_BTN_HOME, 900);
    CHECK(!band_running() && !count(1, 1), "HOME held: quiet");

    /* the records, and the river */
    h1_key(7, 1);
    go(200);
    KNOBS_NOW(I_BAND)[0] = 0;
    go(30);
    n = 0;
    go(bar);
    CHECK(kinds(1) > 1 && !kinds(0) && !band_playing(0) && band_playing(1), "DRUMS at 0: their record stops, the bass goes on");
    KNOBS_NOW(I_BAND)[0] = 75;
    KNOBS_NOW(I_BAND)[1] = 0;
    go(30);
    CHECK(bass_note() < 0, "BASS at 0: it lets go at once");
    n = 0;
    go(bar);
    CHECK(kinds(0) > 5 && !kinds(1), "and the drums are back");
    KNOBS_NOW(I_BAND)[1] = 75;
    tap(H1_BTN_OCTUP);
    CHECK(st.octave == 1 && (h1_button_leds() >> H1_BTN_OCTUP & 1), "OCT is the octave with the records up");
    tap(H1_BTN_OCTDN);
    CHECK(st.octave == 0 && !(h1_button_leds() >> H1_BTN_OCTDN & 1), "and back");
    tap(H1_BTN_HOME);
    CHECK(band_running() && chords_view(), "HOME: the river, and they play on");
    i = KNOBS_NOW(I_BAND)[0];
    h1_encoder(H1_ENC_K1, 1);
    CHECK(KNOBS_NOW(I_BAND)[0] == i, "and the knobs the chords'");
    tap(H1_BTN_HOME);
    CHECK(!chords_view(), "and HOME again: the records");
    hold(H1_BTN_ARP, 700);
    CHECK(chords_view() && !chords_on() && chords_live(), "ARP held: the river");
    hold(H1_BTN_ARP, 700);
    CHECK(!chords_view() && !chords_on() && chords_live(), "and held again the records: its keys are always chords");
    h1_key(7, 0);

    /* an inverted SPREAD keeps the root under the chord */
    for (i = 0; i < 8; i++) {
        chords_turn(1, i);
        h1_key(14, 1);
        go(120);
        CHECK(count(0, 1) == 4 && (eng_band_heard(0) - 1) % 12 == 7, "however it is SPREAD, the chord is heard as what it is");
        h1_key(14, 0);
        go(60);
    }
    chords_turn(1, 5);

    /* the knobs, the volume, the style */
    h1_key(7, 1);
    n = 0; go(bar);
    {
        float a = drum_amp(), b, c;
        KNOBS_NOW(I_BAND)[0] = 30;
        n = 0; go(bar);
        b = drum_amp();
        KNOBS_NOW(I_BAND)[0] = 75;
        st.ip[I_BAND].mix[IP_CUT] = 50;
        n = 0; go(bar);
        c = drum_amp();
        CHECK(b > 0 && b < a * 0.3f && c > 0 && c < a * 0.4f, "DRUMS turns them down, and so does the instrument's volume");
        st.ip[I_BAND].mix[IP_CUT] = 0;
    }
    h1_encoder(H1_ENC_ALGO, 3);
    CHECK(st.glo[0] == 112 && st.ip[I_BAND].algo == 3, "DISCO, and the tempo is still where it was");
    h1_key(7, 0);
    keys();
    {
        static H1State was;
        uint32_t sz;
        memcpy(&was, h1_state(&sz), sizeof was);
        h1_init(44100);
        CHECK(!band_running(), "as new, nothing plays");
        CHECK(h1_state_load(&was, sz) == 0 && st.inst == I_BAND && st.ip[I_BAND].algo == 3 && !band_running(), "a power-off keeps the style");
        was.ninst = 15;
        CHECK(h1_state_load(&was, sz) == 0 && st.ip[I_BAND].algo == 0 && KNOBS(I_BAND, 0)[0] == 75, "a state from before there was a BAND has it as new");
    }
    ringing();

    /* over MIDI: the chord is heard from its notes */
    fresh();
    h1_midi(0x90, 57, 100); h1_midi(0x90, 60, 100); h1_midi(0x90, 64, 100);
    go(60);
    CHECK(band_running() && bass_note() == 33, "A minor over MIDI: the bass on A");
    h1_midi(0x80, 57, 0); h1_midi(0x80, 60, 0); h1_midi(0x80, 64, 0);
    h1_midi(0x90, 53, 100); h1_midi(0x90, 57, 100); h1_midi(0x90, 60, 100);
    go(60);
    CHECK(bass_note() == 29, "and F");
    h1_midi(0x80, 53, 0); h1_midi(0x80, 57, 0); h1_midi(0x80, 60, 0);
}

static void recorded(void)
{
    int ok_keys = 1;
    static uint8_t blob[H1_LOOP_MAX];
    static H1State was;
    const uint8_t *b;
    uint32_t sz, k;
    int pc[8], i;
    float a;
    fresh();
    take();
    CHECK(eng_loop_used() == 16, "two chords: eight notes and their ends, and no more");
    h1_encoder(H1_ENC_ALGO, 3);
    n = 0;
    go(bar_ms() * 2);
    for (i = k = 0; i < n; i++)
        k += lg[i].inst == 5;
    CHECK(!k && n > 20, "and what is recorded keeps the style it was played in (TWANG's bass, not URCHIN's)");
    inst(0);
    CHECK(roots(4, pc) == 4 && pc[0] == 0 && pc[1] == 7 && pc[2] == 0 && pc[3] == 7, "round and round under another instrument: C G C G");
    tap(H1_BTN_PLAY);
    CHECK(!band_running() && !count(1, 1) && !count(0, 1), "PLAY stops the lot");
    tap(H1_BTN_PLAY);
    go(200);
    CHECK(band_running(), "and PLAY brings it back, whatever is in hand: it is in the loop");
    {                                            /* in one bar with it */
        SeqInfo q;
        f32 d;
        eng_seq_info(&q);
        d = absf(q.lat * 384.0f - band_bar());      /* (lat: in bars) */
        CHECK(minf(d, absf(d - 384.0f)) < 2.0f, "in the loop's bar");
    }
    /* the layer: its volume, its mute */
    n = 0; go(bar_ms());
    a = drum_amp();
    st.layer[0].rsv[0] = 50;
    n = 0; go(bar_ms());
    CHECK(drum_amp() > 0 && drum_amp() < a * 0.4f, "its layer turned down, the drums are");
    st.layer[0].rsv[1] |= LAY_MUTE;
    go(30);
    CHECK(!band_running() && !count(1, 1), "muted, they stop");
    st.layer[0].rsv[1] &= (uint8_t)~LAY_MUTE;
    st.layer[0].rsv[0] = 0;
    go(bar_ms() * 2);
    CHECK(band_running(), "and come back with its next chord");
    /* saved and read */
    tap(H1_BTN_PLAY);
    b = eng_loop_blob(&sz);
    memcpy(blob, b, sz);
    memcpy(&was, h1_state(&k), sizeof was);
    h1_init(44100);
    CHECK(h1_state_load(&was, k) == 0 && eng_loop_load(blob, sz) == 0, "saved and read");
    tap(H1_BTN_PLAY);
    CHECK(roots(2, pc) == 2 && pc[0] == 0 && pc[1] == 7, "it knows its chords still");
    for (i = 0; i < (int)sz - 12; i += 8)
        blob[12 + i + 3] |= 0x7E;                /* (cues there are none of) */
    tap(H1_BTN_PLAY);
    CHECK(eng_loop_load(blob, sz) == 0, "a loop with nonsense for chords is read");
    tap(H1_BTN_PLAY);
    go(bar_ms());
    /* cleared */
    eng_post(EV_CLEAR, 0);
    go(100);
    CHECK(!band_running() && !count(1, 1), "the loop cleared, what it played goes with it");

    /* however the first chord is struck against the metronome */
    {
        static const int8_t AT[6] = {-60, -30, -9, 0, 9, 30};
        for (i = 0; i < 6; i++)
            offbeat(0, AT[i]);
        offbeat(1, -30);
        offbeat(1, -9);
        offbeat(1, 0);
    }
    /* recorded on one instrument, it stays there */
    fresh();
    KNOBS_NOW(I_BAND)[2] = 13;                   /* (not MOCHI) */
    k = band_keys(0);
    take();
    KNOBS_NOW(I_BAND)[2] = 0;
    inst(14);
    go(bar_ms());
    for (i = sz = 0; i < 40; i++, go(50))
        sz = (uint32_t)imax((int)sz, on((int)k)), ok_keys &= on(14) == 0;
    CHECK(sz == 4 && ok_keys, "a loop's chords stay on the instrument they were recorded on");

    /* strummed, snapped; and through the ARP, one note at a time from the top */
    fresh();
    chords_turn(2, 100);
    st.seq[3] = 1;
    take();
    CHECK(roots(2, pc) == 2 && pc[0] == 0 && pc[1] == 7, "strummed and snapped");
    fresh();
    st.ip[I_BAND].arp[0] = 2;
    take();
    CHECK(roots(2, pc) == 2 && pc[0] == 0 && pc[1] == 7, "through the ARP, downwards");
    /* LAYERS off */
    fresh();
    st.seq[6] = 0;
    go(50);
    take();
    CHECK(roots(2, pc) == 2 && pc[0] == 0 && pc[1] == 7, "with LAYERS off");
    inst(3);
    go(500);
    tap(H1_BTN_PLAY);
    go(100);
    CHECK(!count(1, 1) && !band_running(), "and another instrument then: PLAY lets go of all of it");

    /* a step pattern: a chord on the first step and one on the ninth */
    fresh();
    st.seq[0] = SEQ_STEP;
    st.seq[1] = 0;
    eng_post(EV_SEQ_MODE, 0);
    go(30);
    for (i = 0; i < 4; i++) {
        static const uint8_t CH[2][4] = {{57, 60, 64, 67}, {53, 57, 60, 64}};      /* Am7, Fmaj7 */
        st.steps[0][i] = CH[0][i] + 1;
        st.steps[8][i] = CH[1][i] + 1;
        st.step_part[0][i] = st.step_part[8][i] = PART(I_BAND, 0);
    }
    inst(0);
    tap(H1_BTN_PLAY);
    go(100);
    CHECK(bass_note() == 33, "a pattern's chord: A");
    go(bar_ms() / 2);
    CHECK(bass_note() == 29, "and F on its ninth step");
    tap(H1_BTN_PLAY);
    CHECK(!band_running() && !count(1, 1), "PLAY stops it");

    /* over a pattern of BONK's own: letting go of the records' drums lets go of nothing of the pattern's */
    fresh();
    st.seq[0] = SEQ_STEP;
    eng_post(EV_SEQ_MODE, 0);
    go(30);
    for (i = 0; i < 16; i++) {
        st.steps[i][0] = 72 + 1;
        st.step_part[i][0] = PART(4, 2);
    }
    tap(H1_BTN_PLAY);
    h1_key(7, 1);
    {
        int j, all = 0, bad = 0;
        for (i = 0; i < 100; i++) {
            int x = 0, y = 0;
            go(7);
            for (j = 0; j < NVOICE; j++) x += voices[j].stage && voices[j].gate && voices[j].seq == 3;
            eng_band_off(0, 0);
            for (j = 0; j < NVOICE; j++) y += voices[j].stage && voices[j].gate && voices[j].seq == 3;
            all += x;
            bad += x != y;
        }
        CHECK(all > 40 && !bad, "a step pattern's drums are its own");
    }
    h1_key(7, 0);
}

static void styles(int first)
{
    int i, j, k;
    for (i = first; i < first + 2 && i < NALGOS(I_BAND); i++)
        for (j = 0; j < 5; j++) {
            f32 st16;
            int bad = 0, late;
            fresh();
            st.seq[2] = (uint8_t)j;
            h1_encoder(H1_ENC_ALGO, i);
            KNOBS_NOW(I_BAND)[3] = (uint8_t)(j * 25);
            st.glo[0] = (uint8_t)(70 + 7 * i);
            st16 = 44100.0f * 15.0f / (f32)st.glo[0];
            n = 0;
            h1_key(7, 1);
            go(240000 * 9 / st.glo[0]);
            for (k = 0; k < n; k++) {
                f32 at = (f32)(lg[k].f - lg[0].f) / st16;
                late = (int)((at - (f32)(int)at) * 24.0f + 0.5f);
                bad += late > 10 && late < 23;
            }
            CHECK(n > 24 && !bad, "a style is on the grid");
            CHECK(count(0, 1) == 4, "and leaves the chord be");
            tap(H1_BTN_PLAY);
            CHECK(!count(1, 1), "and lets go");
            h1_key(7, 0);
        }
}

int main(int argc, char **argv)
{
    int part = argc > 1 ? atoi(argv[1]) : -1, i;
    if (part <= 0) {
        played();
        recorded();
    }
    for (i = 0; i < 7; i++)
        if (part < 0 || part == i + 1)
            styles(i * 2);
    printf("band%s%s: %d checks, %d failed\n", argc > 1 ? " " : "", argc > 1 ? argv[1] : "", checks, fails);
    return fails != 0;
}

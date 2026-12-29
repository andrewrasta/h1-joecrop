/* h1 - the 808's grid: eleven drums by sixteen steps, eight beats of it (beat.c), and its sounds (inst_eight.c).
 * With -DH1_808. Without it there is no such instrument, and what the rest asks of it here is answered by nothing. */
#pragma once
#include "internal.h"
#ifdef H1_808
#define INST_808 15                              /* its place in insts[] */
#define NDRUM 11
#define NBEAT 8
#define NBSTEP 16
#define NBSND 8
#define NBDET 320
enum { D_BD, D_SD, D_LT, D_MT, D_HT, D_RS, D_CP, D_CB, D_CY, D_OH, D_CH };
enum { S_TUNE, S_DECAY, S_TONE, S_LEVEL, S_SLIDE, S_DRIVE, S_PUNCH, S_PAN };
/* Saved with the loop, byte for byte (h1.c, song_parts), so all of it is bytes. A step is two bits, off, soft, full or
 * accented. What more a step has (its own pitch, a chance, a roll) is in a list, three bytes for each step that has any:
 * most have none, and a loop's record in the flash has not the room for all of them. */
typedef struct Beat {
    uint8_t step[NBEAT][NDRUM][NBSTEP / 4];
    uint8_t len[NBEAT];                          /* 1..16; 0 is 16 */
    uint8_t snd[NDRUM][NBSND];                   /* 0..100, each drum's own eight */
    uint8_t mute[2];                             /* a bit a drum */
    uint8_t ndet[2];
    uint8_t det[NBDET][3];
} Beat;
extern Beat beat;
typedef struct Det { uint8_t pitch, chance, roll; } Det;   /* 12 is no pitch of its own; 0: always; 0: one hit */

/* the main loop's */
void beat_reset(void);                           /* everything as new: empty beats, the sounds as they came */
void beat_sounds(int drum);                      /* a drum's sounds as they came; < 0 all */
void beat_tidy(void);                            /* what was loaded, brought into range */
int beat_as_new(void);                           /* nothing in it to save */
int beat_settled(void);                          /* no edit for a moment (running, eight seconds): time to save it */
int beat_empty(void);                            /* no step in any beat */
int beat_live(void);                             /* the 808 is the instrument in hand */
int beat_hand(void);                             /* the drum in hand, */
int beat_steps(void);                            /* and how long its beat is */
const char *beat_drum(void);                     /* its name */
int beat_key(int key, int down, int vel, uint32_t held);   /* 1: a chord of buttons took it (held: H1_BTN bits) */
void beat_let_go(void);
void beat_length(int d);
void beat_page(void);
void beat_rec(void);
int beat_recording(void);
void beat_clear(int all);
int beat_copy(int d);                            /* the beat in hand into the next one along; which that is */
const char *beat_knob(int i, int *v, int *max, const char **text);
void beat_turn(int i, int v);
uint32_t beat_leds(int lit);
void beat_frame(uint32_t ms);
void beat_draw(const Vis *vis);
int beat_full(void);                             /* a step has had no room for its details since last asked */

/* the engine's */
int beat_on(void);
f32 beat_bar(void);                              /* ticks into the bar */
void beat_start(f32 ticks);
void beat_stop(void);
void beat_tick(f32 dticks);
void eng_hit(int drum, int vel, int pitch);      /* synth.c */
extern f32 eight_pitch;                          /* the step's own pitch, for the voice about to start */
int eight_note_of(int drum);
int eight_drum_of(int note);
#else
#define INST_808 (-1)
static inline int beat_live(void) { return 0; }
static inline int beat_on(void) { return 0; }
static inline f32 beat_bar(void) { return 0.0f; }
static inline void beat_start(f32 t) { (void)t; }
static inline void beat_stop(void) {}
static inline void beat_tick(f32 dt) { (void)dt; }
static inline int beat_empty(void) { return 1; }
static inline int beat_as_new(void) { return 1; }
static inline int beat_settled(void) { return 1; }
static inline int beat_full(void) { return 0; }
static inline void beat_reset(void) {}
static inline void beat_tidy(void) {}
static inline void beat_sounds(int d) { (void)d; }
static inline void beat_frame(uint32_t ms) { (void)ms; }
static inline void beat_let_go(void) {}
static inline void beat_length(int d) { (void)d; }
static inline void beat_page(void) {}
static inline void beat_rec(void) {}
static inline void beat_clear(int all) { (void)all; }
static inline void beat_turn(int i, int v) { (void)i; (void)v; }
static inline int beat_recording(void) { return 0; }
static inline int beat_hand(void) { return 0; }
static inline int beat_steps(void) { return 0; }
static inline int beat_copy(int d) { return d; }
static inline const char *beat_drum(void) { return ""; }
static inline uint32_t beat_leds(int lit) { (void)lit; return 0; }
static inline int beat_key(int k, int dn, int vel, uint32_t held) { (void)k; (void)dn; (void)vel; (void)held; return 0; }
static inline const char *beat_knob(int i, int *v, int *max, const char **t) { (void)i; *v = 0; *max = 1; *t = 0; return ""; }
#endif

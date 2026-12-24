/*
 * mixer.h - HF3 Schedule notes + HF4 Mix voices (Hub Design Definition, section 2)
 *
 * Other tasks ask for a note to start at a given time (microseconds on the
 * esp_timer clock). The mixer turns that time into an exact sample position,
 * so every note plays a fixed delay after its press, whatever the polling and
 * block timing did in between (requirement F-22, P-02).
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#define MIXER_VOICES          8      /* notes sounding at once (F-12) */
#define MIXER_SLOTS           10     /* 8 sounding + 2 for fade-out tails */
#define MIXER_FADE_SAMPLES    88     /* 2 ms fade on steal and retrigger (A12, F-19) */
#define MIXER_VOLUME_STEPS    8      /* steps 0..7, 4 dB apart (A9) */
#ifndef MIXER_FIXED_DELAY_US
#define MIXER_FIXED_DELAY_US  8500   /* press time stamp to sound, section 4 */
#endif

typedef struct {
    uint32_t requests;      /* notes asked for */
    uint32_t late;          /* onset already passed when rendered (should stay 0) */
    uint32_t steals;        /* oldest voice replaced (F-13) */
    uint32_t retriggers;    /* same note restarted (F-14) */
    uint32_t max_active;    /* most voices sounding at once */
    uint32_t render_us_max; /* worst render time of one block, for the WCET check */
} mixer_stats_t;

void mixer_init(void);

/* Ask for a note (MIDI 60..72) to sound MIXER_FIXED_DELAY_US after press_time_us.
 * Safe to call from any task (not from an ISR). Returns false if the queue is full. */
bool mixer_request(uint8_t midi, int64_t press_time_us);

/* Audio task only: render the next block of mono samples into out[].
 * Returns true if at least one voice started inside this block. */
bool mixer_render(int16_t *out);

/* Audio task only: call right after each block has been handed to I2S. */
void mixer_block_written(int64_t now_us);

void mixer_set_volume_step(int step);
int  mixer_get_volume_step(void);
void mixer_get_stats(mixer_stats_t *out);

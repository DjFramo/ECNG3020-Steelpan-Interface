/*
 * audio_out.h - HF5 Output audio (Hub Design Definition, section 2)
 *
 * One I2S standard-mode (Philips) TX channel, 44.1 kHz, 16-bit stereo frames,
 * feeding the MAX98357A and the PCM5102 from the same three pins.
 * The DMA ring is AUDIO_DMA_BUFFERS x AUDIO_BLOCK_FRAMES frames; that ring is
 * the largest term in the latency budget (section 4).
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

#define AUDIO_SAMPLE_RATE_HZ  44100
/* The defaults are the design values. A test build may override them from the
 * command line (see bringup/b05_render_timing/CMakeLists.txt). */
#ifndef AUDIO_BLOCK_FRAMES
#define AUDIO_BLOCK_FRAMES    64      /* 1.45 ms per block at 44.1 kHz */
#endif
#ifndef AUDIO_DMA_BUFFERS
#define AUDIO_DMA_BUFFERS     3       /* 3 x 64 frames = 4.35 ms queued */
#endif

/* Start the I2S channel and pre-fill it with silence. Audio stays muted
 * (AUDIO_EN low) until audio_out_unmute() is called. */
esp_err_t audio_out_init(void);

void audio_out_unmute(void);
void audio_out_mute(void);

/* Write one block of AUDIO_BLOCK_FRAMES mono samples. Each sample is copied
 * to left and right. Blocks until the DMA ring has room, which is what paces
 * the audio task. Returns ESP_OK or the driver error. */
esp_err_t audio_out_write_mono(const int16_t *mono_block);

/* Number of times the DMA ring ran empty (silence was sent). Requirement P-13. */
uint32_t audio_out_underruns(void);

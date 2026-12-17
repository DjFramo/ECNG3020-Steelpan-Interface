/*
 * B02 i2s_sine - Level 0 tests H-T03 (MAX98357A + speaker) and H-T04 (PCM5102)
 *
 * Plays a 440 Hz sine at -12 dBFS through the same I2S path the real firmware
 * uses (audio_out component, 3 x 64-frame DMA ring): 2 s on, 1 s off, forever.
 *
 * Pass if:
 *   - a steady A4 tone is heard from the speaker, with no clicks except at the
 *     on/off edges, and silence in the gaps;
 *   - the same tone is heard on headphones in the PCM5102 jack (keep the volume
 *     low first: line level is about 2 V RMS at full scale);
 *   - the log reports "underruns 0" every cycle.
 * A scope on BCLK should read about 1.41 MHz and on WS 44.1 kHz.
 */
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "hub_board.h"
#include "audio_out.h"

static const char *TAG = "b02";

#define TONE_HZ        440.0f
#define TONE_DBFS      (-12.0f)
#define ON_BLOCKS      (2 * AUDIO_SAMPLE_RATE_HZ / AUDIO_BLOCK_FRAMES)   /* about 2 s */
#define OFF_BLOCKS     (1 * AUDIO_SAMPLE_RATE_HZ / AUDIO_BLOCK_FRAMES)   /* about 1 s */

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());
    ESP_ERROR_CHECK(audio_out_init());
    audio_out_unmute();

    const float amp = 32767.0f * powf(10.0f, TONE_DBFS / 20.0f);
    const float step = 2.0f * (float)M_PI * TONE_HZ / AUDIO_SAMPLE_RATE_HZ;
    float phase = 0.0f;
    int16_t block[AUDIO_BLOCK_FRAMES];

    while (1) {
        for (int b = 0; b < ON_BLOCKS; b++) {
            for (int i = 0; i < AUDIO_BLOCK_FRAMES; i++) {
                block[i] = (int16_t)lrintf(amp * sinf(phase));
                phase += step;
                if (phase > 2.0f * (float)M_PI) {
                    phase -= 2.0f * (float)M_PI;
                }
            }
            ESP_ERROR_CHECK(audio_out_write_mono(block));
        }
        for (int i = 0; i < AUDIO_BLOCK_FRAMES; i++) {
            block[i] = 0;
        }
        phase = 0.0f;
        for (int b = 0; b < OFF_BLOCKS; b++) {
            ESP_ERROR_CHECK(audio_out_write_mono(block));
        }
        ESP_LOGI(TAG, "cycle done, underruns %lu", (unsigned long)audio_out_underruns());
    }
}

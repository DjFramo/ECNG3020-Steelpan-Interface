/*
 * B04 samples - Level 0 test H-T07 (sample partition) and unit test U-T01
 *
 * Maps the "samples" partition and plays the 13 notes C4..C5 one after another,
 * one voice at a time, with a 0.3 s gap, then repeats. No mixer is involved,
 * so any fault here is in flashing, the partition, or the sample table.
 *
 * Pass if:
 *   - the log shows "mapped 1366536 bytes";
 *   - each logged note name is heard once, rising in pitch, C4 to C5;
 *   - no note is cut short or runs into the next (length comes from the table);
 *   - "underruns 0" at the end of each run.
 * If the log says the partition is erased, run "idf.py flash" with
 * samples/samples.bin in place (see samples/README.txt).
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "hub_board.h"
#include "audio_out.h"
#include "sample_store.h"

static const char *TAG = "b04";

#define GAP_BLOCKS  (AUDIO_SAMPLE_RATE_HZ * 3 / 10 / AUDIO_BLOCK_FRAMES)   /* about 0.3 s */

static void play_note(uint8_t midi)
{
    const int16_t *s;
    uint32_t n;
    if (!sample_store_get(midi, &s, &n)) {
        ESP_LOGE(TAG, "no sample for MIDI %u", midi);
        return;
    }
    ESP_LOGI(TAG, "%-3s MIDI %u, %lu samples (%.2f s)", SAMPLE_TABLE[midi - SAMPLE_MIDI_BASE].name,
             midi, (unsigned long)n, (double)n / AUDIO_SAMPLE_RATE_HZ);

    int16_t block[AUDIO_BLOCK_FRAMES];
    for (uint32_t pos = 0; pos < n; pos += AUDIO_BLOCK_FRAMES) {
        uint32_t take = (n - pos < AUDIO_BLOCK_FRAMES) ? (n - pos) : AUDIO_BLOCK_FRAMES;
        memcpy(block, s + pos, take * sizeof(int16_t));
        memset(block + take, 0, (AUDIO_BLOCK_FRAMES - take) * sizeof(int16_t));
        audio_out_write_mono(block);
    }
    memset(block, 0, sizeof(block));
    for (int g = 0; g < GAP_BLOCKS; g++) {
        audio_out_write_mono(block);
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());
    esp_err_t err = sample_store_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "sample store failed (%s); stopping", esp_err_to_name(err));
        return;
    }
    ESP_ERROR_CHECK(audio_out_init());
    audio_out_unmute();

    while (1) {
        for (uint8_t m = SAMPLE_MIDI_BASE; m < SAMPLE_MIDI_BASE + SAMPLE_COUNT; m++) {
            play_note(m);
        }
        ESP_LOGI(TAG, "run done, underruns %lu", (unsigned long)audio_out_underruns());
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

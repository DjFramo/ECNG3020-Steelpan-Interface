/*
 * audio_out.c - I2S output to MAX98357A (speaker) and PCM5102 (line-out).
 *
 * Driver sequence (ESP-IDF i2s_std): new channel -> init std mode (clock,
 * slot, gpio) -> enable -> write. ESP-IDF v6 removed the legacy driver/i2s.h,
 * so this is the only supported route.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "audio_out.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_attr.h"
#include "hub_board.h"

static const char *TAG = "audio_out";

static i2s_chan_handle_t s_tx;
static volatile uint32_t s_underruns;
static int16_t s_stereo[AUDIO_BLOCK_FRAMES * 2];

/* Called from the I2S interrupt when the driver had no new data to send.
 * auto_clear is on, so silence went out; we only count it. */
static IRAM_ATTR bool on_send_q_ovf(i2s_chan_handle_t handle, i2s_event_data_t *event, void *user_ctx)
{
    (void)handle;
    (void)event;
    (void)user_ctx;
    s_underruns++;
    return false;   /* no task was woken */
}

esp_err_t audio_out_init(void)
{
    hub_audio_enable(false);

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = AUDIO_DMA_BUFFERS;
    chan_cfg.dma_frame_num = AUDIO_BLOCK_FRAMES;
    chan_cfg.auto_clear_after_cb = true;     /* send zeros on underrun, never stale audio */
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx, NULL), TAG, "new channel");

    i2s_std_config_t std_cfg = {
        .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE_HZ),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,        /* neither chip needs MCLK (PCM5102 SCK tied to GND) */
            .bclk = PIN_I2S_BCLK,
            .ws   = PIN_I2S_WS,
            .dout = PIN_I2S_DOUT,
            .din  = I2S_GPIO_UNUSED,
            .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &std_cfg), TAG, "init std mode");

    i2s_event_callbacks_t cbs = { .on_send_q_ovf = on_send_q_ovf };
    ESP_RETURN_ON_ERROR(i2s_channel_register_event_callback(s_tx, &cbs, NULL), TAG, "callbacks");

    /* Pre-load silence so the first real block does not start mid-buffer. */
    memset(s_stereo, 0, sizeof(s_stereo));
    size_t loaded = sizeof(s_stereo);
    while (loaded == sizeof(s_stereo)) {
        ESP_RETURN_ON_ERROR(i2s_channel_preload_data(s_tx, s_stereo, sizeof(s_stereo), &loaded), TAG, "preload");
    }
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_tx), TAG, "enable");

    ESP_LOGI(TAG, "I2S up: %d Hz, 16-bit stereo, DMA %d x %d frames",
             AUDIO_SAMPLE_RATE_HZ, AUDIO_DMA_BUFFERS, AUDIO_BLOCK_FRAMES);
    return ESP_OK;
}

void audio_out_unmute(void) { hub_audio_enable(true); }
void audio_out_mute(void)   { hub_audio_enable(false); }

esp_err_t audio_out_write_mono(const int16_t *mono_block)
{
    for (int i = 0; i < AUDIO_BLOCK_FRAMES; i++) {
        s_stereo[2 * i]     = mono_block[i];   /* left  */
        s_stereo[2 * i + 1] = mono_block[i];   /* right */
    }
    size_t written = 0;
    return i2s_channel_write(s_tx, s_stereo, sizeof(s_stereo), &written, portMAX_DELAY);
}

uint32_t audio_out_underruns(void) { return s_underruns; }

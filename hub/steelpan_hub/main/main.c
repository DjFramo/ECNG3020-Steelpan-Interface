/*
 * steelpan_hub - Phase 1 build (Hub Design Definition, sections 2 to 4)
 *
 * What this build does:
 *   - HF1 start-up: pins safe, samples mapped, I2S running, then unmute.
 *   - HF4/HF5: 8-voice mixer feeding the MAX98357A and PCM5102.
 *   - A GPIO button stands in for a tile (timeline task "GPIO button
 *     stand-in"): BTN_A plays the next note of the C major scale, BTN_B plays
 *     all 8 scale notes at once (polyphony and clipping check, P-12).
 *   - Each press is time-stamped in the interrupt and played a fixed
 *     MIXER_FIXED_DELAY_US later (F-22), so the first latency test can run.
 *   - LATENCY_MARK goes high for one block when a voice starts (F-21).
 *     Note: the mark is raised when the block is rendered, which is a constant
 *     (AUDIO_DMA_BUFFERS - 1) blocks before that block is heard.
 * Tile polling (HF2), learn mode (HF7) and the note map (HF8) come in Phase 2.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "hub_board.h"
#include "audio_out.h"
#include "sample_store.h"
#include "mixer.h"

static const char *TAG = "hub";

/* Task priorities: rate monotonic order (section 3). */
#define PRIO_AUDIO     10
#define PRIO_INPUT     9
#define STACK_AUDIO    4096
#define STACK_INPUT    3072

#define BUTTON_LOCKOUT_US  50000   /* ignore further edges for 50 ms after a press */

typedef struct {
    gpio_num_t pin;
    int64_t    t_us;
} press_t;

static QueueHandle_t s_press_q;

static const uint8_t SCALE[8] = { 60, 62, 64, 65, 67, 69, 71, 72 };   /* C4..C5 diatonic */

/* T1 audio_task: render a block, hand it to I2S (blocks while the ring is full). */
static void audio_task(void *arg)
{
    int16_t block[AUDIO_BLOCK_FRAMES];
    int mark_blocks = 0;
    while (1) {
        if (mixer_render(block)) {
            mark_blocks = 1;
        }
        hub_marker_set(mark_blocks > 0);
        if (mark_blocks > 0) {
            mark_blocks--;
        }
        audio_out_write_mono(block);
        mixer_block_written(esp_timer_get_time());
    }
}

/* Button interrupt: time-stamp the falling edge, nothing else. */
static void IRAM_ATTR button_isr(void *arg)
{
    press_t p = { .pin = (gpio_num_t)(intptr_t)arg, .t_us = esp_timer_get_time() };
    BaseType_t woke = pdFALSE;
    xQueueSendFromISR(s_press_q, &p, &woke);
    if (woke) {
        portYIELD_FROM_ISR();
    }
}

/* Stand-in for T2 poll_task: turns button presses into note requests. */
static void input_task(void *arg)
{
    int64_t last_a = 0, last_b = 0;
    int next = 0;
    press_t p;
    while (1) {
        if (xQueueReceive(s_press_q, &p, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        if (p.pin == PIN_BTN_A) {
            if (p.t_us - last_a < BUTTON_LOCKOUT_US) {
                continue;                  /* contact bounce */
            }
            last_a = p.t_us;
            mixer_request(SCALE[next], p.t_us);
            next = (next + 1) % 8;
        } else if (p.pin == PIN_BTN_B) {
            if (p.t_us - last_b < BUTTON_LOCKOUT_US) {
                continue;
            }
            last_b = p.t_us;
            for (int i = 0; i < 8; i++) {
                mixer_request(SCALE[i], p.t_us);
            }
        }
    }
}

static void buttons_init(void)
{
    s_press_q = xQueueCreate(16, sizeof(press_t));
    configASSERT(s_press_q);
    gpio_set_intr_type(PIN_BTN_A, GPIO_INTR_NEGEDGE);
    gpio_set_intr_type(PIN_BTN_B, GPIO_INTR_NEGEDGE);
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(PIN_BTN_A, button_isr, (void *)(intptr_t)PIN_BTN_A));
    ESP_ERROR_CHECK(gpio_isr_handler_add(PIN_BTN_B, button_isr, (void *)(intptr_t)PIN_BTN_B));
}

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());       /* audio muted, LED off */

    esp_err_t err = sample_store_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "samples unavailable (%s): flash samples.bin, see README", esp_err_to_name(err));
        while (1) {                          /* fast blink = fault (HF9) */
            hub_led_set(true);
            vTaskDelay(pdMS_TO_TICKS(100));
            hub_led_set(false);
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    mixer_init();
    ESP_ERROR_CHECK(audio_out_init());
    xTaskCreate(audio_task, "audio_task", STACK_AUDIO, NULL, PRIO_AUDIO, NULL);
    vTaskDelay(pdMS_TO_TICKS(50));           /* let silence fill the ring, then unmute */
    audio_out_unmute();

    buttons_init();
    xTaskCreate(input_task, "input_task", STACK_INPUT, NULL, PRIO_INPUT, NULL);
    hub_led_set(true);                       /* steady = running (HF9) */
    ESP_LOGI(TAG, "ready: BTN_A = next scale note, BTN_B = 8-note chord");

    while (1) {                              /* diagnostics every 5 s */
        vTaskDelay(pdMS_TO_TICKS(5000));
        mixer_stats_t s;
        mixer_get_stats(&s);
        ESP_LOGI(TAG, "requests %lu late %lu steals %lu retriggers %lu max slots %lu "
                 "render max %lu us underruns %lu",
                 (unsigned long)s.requests, (unsigned long)s.late, (unsigned long)s.steals,
                 (unsigned long)s.retriggers, (unsigned long)s.max_active,
                 (unsigned long)s.render_us_max, (unsigned long)audio_out_underruns());
    }
}

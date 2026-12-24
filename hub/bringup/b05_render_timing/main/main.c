/*
 * B05 render timing - unit test U-T05 (task timing) and an early look at P-13
 *
 * Needs only a bare XIAO ESP32-C3 on USB: no wires, no buttons, no speaker.
 * The program presses the "tiles" itself, so the mixer and the I2S output run
 * exactly as they do in steelpan_hub, and the log reports how long they take.
 *
 * What it runs, in order:
 *   1. Sweep: 1 to 8 notes held sounding, 10 s each.
 *   2. Storm: a new note every 10 ms, so voices are replaced all the time.
 *      This is the worst case: 8 voices plus 2 fade-out tails.
 *   3. Soak: 8 notes held for 60 min (P-13), one line per minute.
 *
 * Each result line starts with "RESULT," so it can be copied out as CSV.
 *
 * Pass if:
 *   - max_us stays under one block (1451 us for 64 samples at 44.1 kHz) in every row;
 *   - underruns and late are 0 in every row;
 *   - max_us is noted and used as the measured C of audio_task's mixer part in
 *     the utilisation check (Hub Design Definition, section 3; estimate 200 us).
 *
 * What it does not show: sound quality, foot-to-sound latency (needs a scope,
 * I-T01), or the cost of tile polling, which does not exist yet.
 */
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "hub_board.h"
#include "audio_out.h"
#include "sample_store.h"
#include "mixer.h"

static const char *TAG = "b05";

#define PRIO_AUDIO       10        /* same as steelpan_hub */
#define STACK_AUDIO      4096
#define SWEEP_S          10
#define STORM_S          20
#define SOAK_MIN         60
#define HOLD_PERIOD_MS   500       /* shortest note is 0.64 s, so notes never run out */
#define STORM_PERIOD_MS  10
#define BLOCK_US         (1000000 * AUDIO_BLOCK_FRAMES / AUDIO_SAMPLE_RATE_HZ)

static const uint8_t SCALE[8] = { 60, 62, 64, 65, 67, 69, 71, 72 };

/* Render-time statistics for the current phase. Written by audio_task,
 * read and cleared by app_main; both sides hold the lock. */
typedef struct {
    uint32_t blocks;
    uint64_t sum_us;
    uint32_t max_us;
} timing_t;

static timing_t     s_t;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static void audio_task(void *arg)
{
    int16_t block[AUDIO_BLOCK_FRAMES];
    while (1) {
        int64_t t0 = esp_timer_get_time();
        mixer_render(block);
        uint32_t dt = (uint32_t)(esp_timer_get_time() - t0);

        taskENTER_CRITICAL(&s_lock);
        s_t.blocks++;
        s_t.sum_us += dt;
        if (dt > s_t.max_us) {
            s_t.max_us = dt;
        }
        taskEXIT_CRITICAL(&s_lock);

        audio_out_write_mono(block);
        mixer_block_written(esp_timer_get_time());
    }
}

static timing_t take_timing(void)
{
    taskENTER_CRITICAL(&s_lock);
    timing_t t = s_t;
    s_t = (timing_t){0};
    taskEXIT_CRITICAL(&s_lock);
    return t;
}

/* Counters that only ever rise; each phase reports the difference. */
typedef struct {
    mixer_stats_t mix;
    uint32_t underruns;
    uint32_t idle_us;
    int64_t  t_us;
} mark_t;

static mark_t take_mark(void)
{
    mark_t m;
    mixer_get_stats(&m.mix);
    m.underruns = audio_out_underruns();
    m.idle_us = (uint32_t)ulTaskGetIdleRunTimeCounter();
    m.t_us = esp_timer_get_time();
    return m;
}

static bool s_all_pass = true;

static void report(const char *phase, int notes, mark_t a)
{
    mark_t b = take_mark();
    timing_t t = take_timing();
    uint32_t under = b.underruns - a.underruns;
    uint32_t late = b.mix.late - a.mix.late;
    uint32_t steals = b.mix.steals - a.mix.steals;
    float mean = t.blocks ? (float)t.sum_us / t.blocks : 0.0f;
    float load = 100.0f - 100.0f * (float)(b.idle_us - a.idle_us) / (float)(b.t_us - a.t_us);
    bool pass = t.blocks > 0 && t.max_us < BLOCK_US && under == 0 && late == 0;
    s_all_pass = s_all_pass && pass;
    ESP_LOGI(TAG, "RESULT,%s,%d,%" PRIu32 ",%.1f,%" PRIu32 ",%.1f,%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%s",
             phase, notes, t.blocks, mean, t.max_us, load, under, late, steals,
             pass ? "PASS" : "FAIL");
}

/* Keep the first n scale notes sounding for the given time. */
static void hold_notes(int n, int ms)
{
    for (int e = 0; e < ms; e += HOLD_PERIOD_MS) {
        int64_t now = esp_timer_get_time();
        for (int i = 0; i < n; i++) {
            mixer_request(SCALE[i], now);
        }
        vTaskDelay(pdMS_TO_TICKS(HOLD_PERIOD_MS));
    }
}

void app_main(void)
{
    ESP_ERROR_CHECK(hub_board_init());
    esp_err_t err = sample_store_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "samples unavailable (%s): see samples/README.txt", esp_err_to_name(err));
        return;
    }
    mixer_init();
    ESP_ERROR_CHECK(audio_out_init());
    xTaskCreate(audio_task, "audio_task", STACK_AUDIO, NULL, PRIO_AUDIO, NULL);
    vTaskDelay(pdMS_TO_TICKS(3000));      /* time to open the monitor */

    ESP_LOGI(TAG, "CPU %d MHz, block %d us, DMA %d x %d", CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ,
             BLOCK_US, AUDIO_DMA_BUFFERS, AUDIO_BLOCK_FRAMES);
    ESP_LOGI(TAG, "fixed delay %d us", MIXER_FIXED_DELAY_US);
    ESP_LOGI(TAG, "RESULT,phase,notes,blocks,mean_us,max_us,cpu_pct,underruns,late,steals,verdict");

    mark_t m;
    for (int n = 1; n <= 8; n++) {
        (void)take_timing();
        m = take_mark();
        hold_notes(n, SWEEP_S * 1000);
        report("sweep", n, m);
    }

    (void)take_timing();
    m = take_mark();
    for (int i = 0; i < STORM_S * 1000 / STORM_PERIOD_MS; i++) {
        mixer_request((uint8_t)(SAMPLE_MIDI_BASE + (i % SAMPLE_COUNT)), esp_timer_get_time());
        vTaskDelay(pdMS_TO_TICKS(STORM_PERIOD_MS));
    }
    report("storm", 8, m);
    ESP_LOGI(TAG, "SHORT TEST %s. Soak starts: leave it for %d min, or stop here.",
             s_all_pass ? "PASS" : "FAIL", SOAK_MIN);

    for (int min = 1; min <= SOAK_MIN; min++) {
        (void)take_timing();
        m = take_mark();
        hold_notes(8, 60000);
        report("soak", 8, m);
    }
    ESP_LOGI(TAG, "ALL DONE: %s", s_all_pass ? "PASS" : "FAIL");
}

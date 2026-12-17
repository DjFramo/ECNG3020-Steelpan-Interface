/*
 * mixer.c - Note scheduling and 8-voice mixing.
 *
 * Fixes the two mixer faults found in Gaitan's firmware:
 *   - overflow: voices are summed at their 16-bit scale in an int32
 *     accumulator (10 slots x 32767 fits easily), and the volume multiply is
 *     done in 64-bit, so nothing wraps before the single clamp at the end;
 *   - no voice stealing: a 9th note replaces the oldest sounding note.
 *
 * Timing model (Hub Design Definition, section 4):
 *   When i2s_channel_write returns, the block just written sits behind
 *   AUDIO_DMA_BUFFERS - 1 others, so it starts to play (N - 1) blocks later.
 *   mixer_block_written() records that moment; mixer_request() uses it to turn
 *   "press time + fixed delay" into the exact sample at which the note starts.
 */
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "mixer.h"
#include "audio_out.h"
#include "sample_store.h"

static const char *TAG = "mixer";

#define QUEUE_LEN     16
#define PENDING_MAX   16
#define ENV_FULL      32767

typedef struct {
    uint8_t midi;
    int64_t onset_sample;
} request_t;

typedef struct {
    const int16_t *data;
    uint32_t len;          /* samples */
    uint32_t pos;          /* next sample to play */
    uint32_t order;        /* start order, smaller = older */
    int32_t  env;          /* Q15 envelope, ENV_FULL while sounding */
    int32_t  env_step;     /* negative while fading out */
    uint16_t delay;        /* silent samples before the voice starts in this block */
    uint8_t  midi;
    bool     active;
    bool     releasing;
} voice_t;

static QueueHandle_t s_queue;
static portMUX_TYPE  s_lock = portMUX_INITIALIZER_UNLOCKED;

/* Shared between the audio task and requesting tasks (guarded by s_lock). */
static int64_t s_ref_us;
static int64_t s_ref_sample;

/* Audio task only. */
static voice_t   s_voice[MIXER_SLOTS];
static request_t s_pending[PENDING_MAX];
static int       s_pending_n;
static int64_t   s_render_pos;      /* first sample of the next block to render */
static uint32_t  s_order;
static int32_t   s_vol_q15[MIXER_VOLUME_STEPS];
static volatile int s_vol_step = MIXER_VOLUME_STEPS - 1;
static mixer_stats_t s_stats;

void mixer_init(void)
{
    s_queue = xQueueCreate(QUEUE_LEN, sizeof(request_t));
    configASSERT(s_queue);
    memset(s_voice, 0, sizeof(s_voice));

    /* Top step is -12 dB: 8 notes whose peaks are -6 dBFS can add up to +12 dB,
     * so -12 dB guarantees no clipping at full volume (requirement P-12).
     * Each lower step is 4 dB quieter (A9). */
    for (int k = 0; k < MIXER_VOLUME_STEPS; k++) {
        float db = -12.0f - 4.0f * (float)(MIXER_VOLUME_STEPS - 1 - k);
        s_vol_q15[k] = (int32_t)lrintf(32767.0f * powf(10.0f, db / 20.0f));
    }

    s_render_pos = 0;
    s_ref_us = esp_timer_get_time();
    s_ref_sample = 0;
}

bool mixer_request(uint8_t midi, int64_t press_time_us)
{
    int64_t ref_us, ref_sample;
    taskENTER_CRITICAL(&s_lock);
    ref_us = s_ref_us;
    ref_sample = s_ref_sample;
    taskEXIT_CRITICAL(&s_lock);

    /* Sample at which the note must start so it is heard at press + delay. */
    int64_t onset_us = press_time_us + MIXER_FIXED_DELAY_US;
    request_t r = {
        .midi = midi,
        .onset_sample = ref_sample - (int64_t)AUDIO_DMA_BUFFERS * AUDIO_BLOCK_FRAMES +
                        (onset_us - ref_us) * AUDIO_SAMPLE_RATE_HZ / 1000000,
    };
    s_stats.requests++;
    return xQueueSend(s_queue, &r, 0) == pdTRUE;
}

void mixer_block_written(int64_t now_us)
{
    taskENTER_CRITICAL(&s_lock);
    s_ref_us = now_us;
    s_ref_sample = s_render_pos;
    taskEXIT_CRITICAL(&s_lock);
}

static void begin_release(voice_t *v)
{
    v->releasing = true;
    v->env_step = -(v->env / MIXER_FADE_SAMPLES);
    if (v->env_step == 0) {
        v->env_step = -1;
    }
}

static void start_voice(uint8_t midi, uint16_t offset)
{
    const int16_t *data;
    uint32_t len;
    if (!sample_store_get(midi, &data, &len)) {
        ESP_LOGW(TAG, "no sample for MIDI %u", midi);
        return;
    }

    int sounding = 0;
    voice_t *oldest = NULL;
    for (int i = 0; i < MIXER_SLOTS; i++) {
        voice_t *v = &s_voice[i];
        if (!v->active || v->releasing) {
            continue;
        }
        if (v->midi == midi) {            /* same note again: restart it (F-14) */
            begin_release(v);
            s_stats.retriggers++;
            continue;
        }
        sounding++;
        if (oldest == NULL || v->order < oldest->order) {
            oldest = v;
        }
    }
    if (sounding >= MIXER_VOICES && oldest != NULL) {   /* replace the oldest (F-13) */
        begin_release(oldest);
        s_stats.steals++;
    }

    voice_t *slot = NULL;
    for (int i = 0; i < MIXER_SLOTS && slot == NULL; i++) {
        if (!s_voice[i].active) {
            slot = &s_voice[i];
        }
    }
    if (slot == NULL) {                   /* every slot busy: cut the quietest tail */
        for (int i = 0; i < MIXER_SLOTS; i++) {
            voice_t *v = &s_voice[i];
            if (v->releasing && (slot == NULL || v->env < slot->env)) {
                slot = v;
            }
        }
    }
    if (slot == NULL) {
        return;   /* cannot happen: at most 8 voices are not releasing */
    }

    *slot = (voice_t){
        .data = data, .len = len, .pos = 0, .order = ++s_order,
        .env = ENV_FULL, .env_step = 0, .delay = offset,
        .midi = midi, .active = true, .releasing = false,
    };
}

bool mixer_render(int16_t *out)
{
    int64_t t0 = esp_timer_get_time();
    const int64_t blk0 = s_render_pos;
    const int64_t blk1 = blk0 + AUDIO_BLOCK_FRAMES;
    bool started = false;

    request_t r;
    while (xQueueReceive(s_queue, &r, 0) == pdTRUE) {
        if (s_pending_n < PENDING_MAX) {
            s_pending[s_pending_n++] = r;
        }
    }

    for (int i = 0; i < s_pending_n; ) {
        if (s_pending[i].onset_sample < blk1) {
            int64_t off = s_pending[i].onset_sample - blk0;
            if (off < 0) {               /* arrived too late for its exact sample */
                off = 0;
                s_stats.late++;
            }
            start_voice(s_pending[i].midi, (uint16_t)off);
            started = true;
            s_pending[i] = s_pending[--s_pending_n];
        } else {
            i++;
        }
    }

    int32_t acc[AUDIO_BLOCK_FRAMES] = {0};
    uint32_t active = 0;
    for (int k = 0; k < MIXER_SLOTS; k++) {
        voice_t *v = &s_voice[k];
        if (!v->active) {
            continue;
        }
        active++;
        for (int i = v->delay; i < AUDIO_BLOCK_FRAMES; i++) {
            if (v->pos >= v->len) {        /* sample ended (F-15) */
                v->active = false;
                break;
            }
            if (v->releasing) {
                v->env += v->env_step;
                if (v->env <= 0) {
                    v->active = false;
                    break;
                }
            }
            acc[i] += ((int32_t)v->data[v->pos++] * v->env) >> 15;
        }
        v->delay = 0;
    }

    const int64_t vol = s_vol_q15[s_vol_step];
    for (int i = 0; i < AUDIO_BLOCK_FRAMES; i++) {
        int64_t y = ((int64_t)acc[i] * vol) >> 15;   /* 64-bit: no overflow */
        if (y > INT16_MAX) {
            y = INT16_MAX;                           /* clamp once, after the sum */
        } else if (y < INT16_MIN) {
            y = INT16_MIN;
        }
        out[i] = (int16_t)y;
    }

    s_render_pos = blk1;
    if (active > s_stats.max_active) {
        s_stats.max_active = active;
    }
    uint32_t dt = (uint32_t)(esp_timer_get_time() - t0);
    if (dt > s_stats.render_us_max) {
        s_stats.render_us_max = dt;
    }
    return started;
}

void mixer_set_volume_step(int step)
{
    if (step < 0) {
        step = 0;
    } else if (step >= MIXER_VOLUME_STEPS) {
        step = MIXER_VOLUME_STEPS - 1;
    }
    s_vol_step = step;
}

int mixer_get_volume_step(void) { return s_vol_step; }

void mixer_get_stats(mixer_stats_t *out) { *out = s_stats; }

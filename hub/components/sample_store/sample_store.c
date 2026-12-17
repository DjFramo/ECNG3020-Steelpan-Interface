/*
 * sample_store.c - Memory-map the "samples" data partition.
 *
 * The 1.37 MB of samples cannot fit in the C3's 400 KB of SRAM, so they stay
 * in flash and the cache maps them into the address space (esp_partition_mmap).
 */
#include "sample_store.h"
#include "esp_partition.h"
#include "esp_log.h"

static const char *TAG = "samples";

#define SAMPLES_PARTITION_SUBTYPE  0x40   /* custom data subtype, see partitions.csv */

static const uint8_t *s_base;
static esp_partition_mmap_handle_t s_handle;

esp_err_t sample_store_init(void)
{
    const esp_partition_t *part = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, SAMPLES_PARTITION_SUBTYPE, "samples");
    if (part == NULL) {
        ESP_LOGE(TAG, "no 'samples' partition: is partitions.csv selected in sdkconfig?");
        return ESP_ERR_NOT_FOUND;
    }
    if (part->size < SAMPLE_BLOB_BYTES) {
        ESP_LOGE(TAG, "partition is %lu bytes, need %lu", (unsigned long)part->size,
                 (unsigned long)SAMPLE_BLOB_BYTES);
        return ESP_ERR_INVALID_SIZE;
    }

    const void *ptr = NULL;
    esp_err_t err = esp_partition_mmap(part, 0, SAMPLE_BLOB_BYTES, ESP_PARTITION_MMAP_DATA, &ptr, &s_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mmap failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Erased flash reads 0xFF. Every note starts with a 0.5 ms fade-in from zero,
     * so the first samples of C4 must be near zero, never 0xFFFF in a row. */
    const uint8_t *p = ptr;
    bool erased = true;
    for (int i = 0; i < 64; i++) {
        if (p[i] != 0xFF) {
            erased = false;
            break;
        }
    }
    if (erased) {
        ESP_LOGE(TAG, "partition is erased: flash samples.bin (see README)");
        esp_partition_munmap(s_handle);
        return ESP_ERR_INVALID_STATE;
    }

    s_base = ptr;
    ESP_LOGI(TAG, "mapped %lu bytes at 0x%08lx (%d notes)", (unsigned long)SAMPLE_BLOB_BYTES,
             (unsigned long)part->address, SAMPLE_COUNT);
    return ESP_OK;
}

bool sample_store_get(uint8_t midi, const int16_t **samples, uint32_t *count)
{
    if (s_base == NULL || midi < SAMPLE_MIDI_BASE || midi >= SAMPLE_MIDI_BASE + SAMPLE_COUNT) {
        return false;
    }
    const sample_entry_t *e = &SAMPLE_TABLE[midi - SAMPLE_MIDI_BASE];
    *samples = (const int16_t *)(s_base + e->offset);   /* offsets are even, so 2-byte aligned */
    *count = e->bytes / 2;
    return true;
}

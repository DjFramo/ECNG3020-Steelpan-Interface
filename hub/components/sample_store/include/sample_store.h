/*
 * sample_store.h - The 13 note samples, memory-mapped from the "samples"
 * flash partition (requirement F-11). Read-only; safe to read from any task.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "sample_table.h"

/* Map the partition and check it. Returns ESP_ERR_NOT_FOUND if the partition
 * is missing, ESP_ERR_INVALID_SIZE if it is too small, and ESP_ERR_INVALID_STATE
 * if it looks erased (samples.bin was never flashed). */
esp_err_t sample_store_init(void);

/* Pointer to the first sample of a note and its length in samples.
 * Returns false for a MIDI number outside 60..72 or before init succeeded. */
bool sample_store_get(uint8_t midi, const int16_t **samples, uint32_t *count);

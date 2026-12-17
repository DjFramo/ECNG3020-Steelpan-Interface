/*
 * sample_table.h - Where each note lives inside samples.bin
 *
 * Values copied from the SASS-E sample pipeline output (PROCESS_SUMMARY.md,
 * section 8, 12 Nov 2026): 13 notes, MIDI 60 (C4) to 72 (C5), SASS-E ctenor-03,
 * 44.1 kHz, 16-bit signed little-endian, mono, headerless.
 * samples.bin SHA-256: 2A6B528BABC74634518F33E10ECC4BB6B8D6BA6BDB429307526FEABF87D8872E
 * If the samples are regenerated, regenerate this table too
 * (tools/check_samples.py prints the expected values).
 */
#pragma once

#include <stdint.h>

#define SAMPLE_RATE_HZ     44100
#define SAMPLE_COUNT       13
#define SAMPLE_MIDI_BASE   60
#define SAMPLE_BLOB_BYTES  1366536u

typedef struct {
    uint8_t     midi;
    const char *name;
    uint32_t    offset;   /* bytes from the start of the partition */
    uint32_t    bytes;    /* length in bytes (2 per sample) */
} sample_entry_t;

static const sample_entry_t SAMPLE_TABLE[SAMPLE_COUNT] = {
    { 60, "C4",        0u, 112776u },
    { 61, "C#4",  112776u, 100456u },
    { 62, "D4",   213232u, 123336u },
    { 63, "D#4",  336568u, 132300u },
    { 64, "E4",   468868u, 107936u },
    { 65, "F4",   576804u, 103096u },
    { 66, "F#4",  679900u, 132300u },
    { 67, "G4",   812200u, 118496u },
    { 68, "G#4",  930696u, 122896u },
    { 69, "A4",  1053592u,  83736u },
    { 70, "A#4", 1137328u,  73176u },
    { 71, "B4",  1210504u,  56456u },
    { 72, "C5",  1266960u,  99576u },
};

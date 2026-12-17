/*
 * tile_protocol.h - hub-to-tile I2C protocol, shared by BOTH sides.
 *
 * Included by the ESP32-C3 hub (ESP-IDF, via hub_board) and by the PIC16 tile
 * firmware (XC8). Change it here only, then rebuild both. Source of truth:
 * Hub Design Definition, section 6; requirements I-04, F-22.
 *
 * Plain C99, no ESP-IDF or XC8 headers, so both compilers accept it.
 */
#ifndef TILE_PROTOCOL_H
#define TILE_PROTOCOL_H

#define TILE_PROTOCOL_VERSION   1u

/* 7-bit I2C addresses of the smart tiles on each spoke (0x14 is the spare) */
#define TILE_ADDR_FIRST         0x10u
#define TILE_ADDR_LAST          0x14u

/* A read returns exactly this many bytes (no register pointer is written) */
#define TILE_REPLY_LEN          3u

/* Byte 0: status */
#define TILE_ST_OWN_PRESSED     (1u << 0)  /* the tile's own sensor is closed      */
#define TILE_ST_DUMB_PRESSED    (1u << 1)  /* the paired dumb tile is closed        */
#define TILE_ST_LATCHED         (1u << 7)  /* a press occurred since the last read  */
#define TILE_ST_RESERVED_MASK   0x7Cu      /* bits 2..6 are always 0                */

/* Bytes 1 and 2: age of the last change of each input (own, then dumb) */
#define TILE_AGE_STEP_US        100u       /* one count = 0.1 ms                    */
#define TILE_AGE_MAX            255u       /* 255 means 25.5 ms or more             */

/* Byte offsets in the reply */
#define TILE_IDX_STATUS         0u
#define TILE_IDX_AGE_OWN        1u
#define TILE_IDX_AGE_DUMB       2u

#endif /* TILE_PROTOCOL_H */

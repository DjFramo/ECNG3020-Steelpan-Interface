/*
 * tile_protocol.h - hub-to-tile I2C protocol, shared by BOTH sides.
 *
 * Included by the ESP32-C3 hub (ESP-IDF, via hub_board) and by the PIC16 pod
 * firmware (XC8). A pod is the PIC board of a smart tile; it reads two identical
 * tiles: the one plugged into its OWN jack and the partner in its PAIR jack. Change it here only, then rebuild both. Source of truth:
 * Hub Design Definition, section 6; requirements I-04, F-22.
 *
 * Plain C99, no ESP-IDF or XC8 headers, so both compilers accept it.
 */
#ifndef TILE_PROTOCOL_H
#define TILE_PROTOCOL_H

#define TILE_PROTOCOL_VERSION   1u

/* 7-bit I2C addresses of the pods (0x14 is the spare). Each pod reads wire
 * links A0..A2 (RC3..RC5, link to GND = 1) at power-up:
 * address = TILE_ADDR_FIRST + (A2*4 + A1*2 + A0). Design Decision Register X15. */
#define TILE_ADDR_FIRST         0x10u
#define TILE_ADDR_LAST          0x14u

/* A read returns exactly this many bytes (no register pointer is written) */
#define TILE_REPLY_LEN          3u

/* Byte 0: status */
#define TILE_ST_OWN_PRESSED     (1u << 0)  /* tile in the OWN jack is pressed      */
#define TILE_ST_PAIR_PRESSED    (1u << 1)  /* tile in the PAIR jack is pressed     */
#define TILE_ST_DUMB_PRESSED    TILE_ST_PAIR_PRESSED /* older name, same bit  */
#define TILE_ST_LATCHED         (1u << 7)  /* a press occurred since the last read  */
#define TILE_ST_RESERVED_MASK   0x7Cu      /* bits 2..6 are always 0                */

/* Bytes 1 and 2: age of the last change of each input (OWN, then PAIR) */
#define TILE_AGE_STEP_US        100u       /* one count = 0.1 ms                    */
#define TILE_AGE_MAX            255u       /* 255 means 25.5 ms or more             */

/* Byte offsets in the reply */
#define TILE_IDX_STATUS         0u
#define TILE_IDX_AGE_OWN        1u
#define TILE_IDX_AGE_PAIR       2u
#define TILE_IDX_AGE_DUMB       TILE_IDX_AGE_PAIR

#endif /* TILE_PROTOCOL_H */

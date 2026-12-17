# Shared protocol

`tile_protocol.h` defines the I2C reply that every smart tile sends to the hub:
addresses, the 3-byte layout and the bit meanings. Both the hub (ESP-IDF) and the
tile (XC8) include this one file, so the two sides cannot drift apart.

| Byte | Meaning |
|---|---|
| 0 | Status: bit 0 own sensor pressed, bit 1 dumb tile pressed, bit 7 press latched since last read, bits 2 to 6 zero |
| 1 | Age of the last change of the own input, 0.1 ms steps, 255 = 25.5 ms or more |
| 2 | Age of the last change of the dumb-tile input, same units |

The hub works out each press time as read time minus age, then plays the note a
fixed 8.5 ms after it (requirement F-22). Source: Hub Design Definition, section 6.

Rule: change the protocol here first, bump `TILE_PROTOCOL_VERSION`, then update
and rebuild both sides in the same commit.

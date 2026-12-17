# Shared protocol

`tile_protocol.h` defines the I2C reply that every pod (the PIC board of a smart
tile) sends to the hub:
addresses, the 3-byte layout and the bit meanings. Both the hub (ESP-IDF) and the
pod (XC8) include this one file, so the two sides cannot drift apart.

| Byte | Meaning |
|---|---|
| 0 | Status: bit 0 OWN tile pressed, bit 1 PAIR tile pressed, bit 7 press latched since last read, bits 2 to 6 zero |
| 1 | Age of the last change of the own input, 0.1 ms steps, 255 = 25.5 ms or more |
| 2 | Age of the last change of the PAIR input, same units |

The hub works out each press time as read time minus age, then plays the note a
fixed 8.5 ms after it (requirement F-22). Pod addresses are 0x10 to 0x14, set by
wire links A0 to A2 on each pod. Sources: Hub Design Definition, section 6;
Tile Construction Package, section 8.

Rule: change the protocol here first, bump `TILE_PROTOCOL_VERSION`, then update
and rebuild both sides in the same commit.

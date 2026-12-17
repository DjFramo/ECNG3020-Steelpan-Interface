# Pod firmware (Phase 2, not started)

All 10 tile bodies are identical and carry no electronics. A pod (one PIC on
stripboard in a small box) sits beside a tile and reads two tiles through 3.5 mm
jacks: OWN and PAIR. The tile next to the pod plays the smart role. Build details:
Tile Construction Package (Claude Doc), sections 2 and 8.

Target: PIC16LF15323 (5 from ECNG stores; 2 PIC16F15323 spares), 14-pin DIP.
Toolchain: MPLAB X IDE + XC8 + MCC, programmed over ICSP with an MPLAB Snap.

## Planned layout

```
tile/
  steelpan_tile.X/     the tile firmware (MPLAB X project)
  bringup/
    t01_blink.X/       PIC alive: clock, LED or scope pin toggles
    t02_inputs.X/      both inputs, debounce, press latch (scope or LED)
    t03_i2c_target.X/  answers the hub at 0x10 with a fixed 3-byte reply
```

Each project includes `../../shared/protocol/tile_protocol.h` (add it under
Project Properties > XC8 Global Options > Include directories), so the reply format
always matches the hub.

## What the firmware must do

Specified in the Hub Design Definition, section 6, and `shared/protocol/README.md`:

- read two debounced inputs (OWN on RA2, PAIR on RC2);
- latch any press until the hub next reads;
- time-stamp each change in 0.1 ms steps and report its age;
- read address links A0 to A2 (RC3 to RC5) at power-up and answer a 3-byte
  I2C read at 0x10 + link value (SCL1 on RC0, SDA1 on RC1).

## Committing MPLAB X projects

Commit `nbproject/project.xml`, `nbproject/configurations.xml`, the sources, and the
MCC configuration (`*.mc3` or `*.mc4`). Do not commit `build/`, `dist/` or
`nbproject/private/` (already in `.gitignore`).

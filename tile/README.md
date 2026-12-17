# Tile firmware (Phase 2, not started)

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

- read two debounced inputs (own sensor, paired dumb tile);
- latch any press until the hub next reads;
- time-stamp each change in 0.1 ms steps and report its age;
- answer a 3-byte I2C read at its address (0x10 to 0x14).

## Committing MPLAB X projects

Commit `nbproject/project.xml`, `nbproject/configurations.xml`, the sources, and the
MCC configuration (`*.mc3` or `*.mc4`). Do not commit `build/`, `dist/` or
`nbproject/private/` (already in `.gitignore`).

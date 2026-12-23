# ECNG 3020: Foot-Actuated Modular Steelpan Interface

Firmware, test code and tools for Dédjorn Frampton's ECNG 3020 final year project
(UWI St. Augustine, 2026/27). All project software lives in this one
repository. The design documents (requirements, design
definition, test plan) are listed in the FYP Document Index; each requirement and
test ID used in the code comments (F-22, H-T03, ...) comes from them; see
`docs/README.md` for the ID scheme and commit conventions.

## Layout

```
shared/protocol/       tile_protocol.h: the I2C reply format, used by hub AND tile
hub/                   ESP32-C3 hub (ESP-IDF v6.1.1)
  components/          shared by every hub project
    hub_board/         hub_pins.h (the pin map) and safe pin start-up
    audio_out/         I2S output, 44.1 kHz, DMA ring 3 x 64 frames
    sample_store/      memory-mapped note samples + sample_table.h
  bringup/             Level 0 component tests (Verification and Test Plan)
    b01_board_alive/   XIAO, flash size, console, buttons, LED, marker
    b02_i2s_sine/      440 Hz tone to MAX98357A + speaker and PCM5102
    b03_i2c_scan/      TCA9548A and each spoke channel
    b04_samples/       samples partition: plays the 13 notes in turn
    b05_render_timing/ mixer timing and CPU load on a bare XIAO, no wiring (U-T05)
  steelpan_hub/        the hub firmware (Phase 1: mixer + button stand-in)
tile/                  PIC16 tile firmware (Phase 2, MPLAB X + XC8)
tools/                 check_samples.py and analysis scripts
hardware/              schematics, wiring, photos, BOM exports
test-results/          evidence for each test run, one folder per test ID
docs/                  index of the design documents and repo conventions
```

## Status

| Part | State |
|---|---|
| Hub bring-up tests B01 to B05 | Written, builds; not yet run on hardware |
| Hub firmware (mixer, F-22 fixed delay) | Written, builds; buttons stand in for tiles |
| Hub tile polling | Not started |
| Tile firmware | Not started |

The `build-hub` GitHub Action compiles every hub project on each push.

## Toolchain (pinned)

- ESP-IDF v6.1.1, VS Code ESP-IDF extension v2.3.0, target esp32c3.
- Board: Seeed XIAO ESP32-C3 over its built-in USB Serial/JTAG (COM4 on the
  development PC), flash method UART.
- Every project's settings are in its `sdkconfig.defaults`. `sdkconfig` itself
  is generated and is not committed.

## Building and flashing a project

1. In VS Code, File > Open Folder, and open the project folder
   (for example `hub/bringup/b02_i2s_sine`), not the repository root.
2. Select ESP-IDF v6.1.1, target esp32c3, board "ESP32-C3 chip (via builtin
   USB-JTAG)", the COM port, flash method UART.
3. Build, Flash, Monitor (the same buttons as for hello_world).

Command line equivalent, from an ESP-IDF terminal in the project folder:

```
idf.py set-target esp32c3
idf.py build flash monitor
```

## Note samples

`b04_samples`, `b05_render_timing` and `steelpan_hub` need the note samples in flash.
Copy `samples.bin` from the SASS-E pipeline's `out/` folder into the project's
`samples/` folder before flashing; `idf.py flash` then writes it to the
`samples` partition at 0x110000 automatically. Check the file first:

```
python tools/check_samples.py hub/steelpan_hub/samples/samples.bin
```

`samples.bin` is not committed (SASS-E is CC BY-NC 4.0; see its ATTRIBUTION.txt).

## Order of work

Run the bring-up tests in order, B01 to B04, and record each result in the
Verification and Test Plan before moving to `steelpan_hub`. B05 needs no wiring, so it
can be run first on a bare XIAO.

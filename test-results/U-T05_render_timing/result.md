# U-T05: mixer render time

| Field | Value |
|---|---|
| Date | 2026-12-24 |
| Tester | Dédjorn Frampton |
| Code version | `3793801` (project `hub/bringup/b05_render_timing`), ESP-IDF v6.1.1 |
| Hardware | One XIAO ESP32-C3 (chip revision 0.4, 160 MHz), bare board on USB, nothing wired |
| Requirement(s) | P-12, P-13 (part), Hub Design Definition task T1 |
| Result | PASS: short test and 60-minute soak, with 3 blocks of 64 samples; short test PASS with 6 blocks of 32 samples |

## Procedure followed

I kept 1 to 8 notes sounding for 10 s each, restarting them every 0.5 s, then sent a new note every 10 ms for 20 s ("storm"),
then kept 8 notes sounding for 60 minutes ("soak"). The mixer
fills one block of 64 samples every 1451 us. A phase passes if the slowest block takes less than
1451 us, with no DMA underruns and no late notes. The samples passed `tools/check_samples.py`. I ran the check again after the tests:
PASS with no warning, so the file is the pipeline output with SHA-256 `2A6B528B...D8872E`.

## Measurements

Short test, first run. The second run, which led into the soak, matched it within 2 us on every row.

| Phase | Notes | Blocks | Mean (us) | Slowest (us) | CPU (%) | Underruns | Late |
|---|---|---|---|---|---|---|---|
| Sweep | 1 | 6890 | 39.6 | 105 | 4.7 | 0 | 0 |
| Sweep | 2 | 6890 | 59.5 | 150 | 6.2 | 0 | 0 |
| Sweep | 3 | 6891 | 79.3 | 195 | 7.6 | 0 | 0 |
| Sweep | 4 | 6890 | 99.1 | 240 | 9.1 | 0 | 0 |
| Sweep | 5 | 6890 | 119.1 | 292 | 10.6 | 0 | 0 |
| Sweep | 6 | 6890 | 138.8 | 294 | 12.0 | 0 | 0 |
| Sweep | 7 | 6890 | 158.3 | 307 | 13.5 | 0 | 0 |
| Sweep | 8 | 6891 | 178.0 | 319 | 14.9 | 0 | 0 |
| Storm | 8 | 13781 | 185.0 | 239 | 15.7 | 0 | 0 |

Soak, 60 rows of one minute each:

| Phase | Notes | Blocks | Mean (us) | Slowest (us) | CPU (%) | Underruns | Late |
|---|---|---|---|---|---|---|---|
| Soak | 8 | 2,480,628 | 177.8 | 317 | 14.9 | 0 | 0 |

- The mean was 177.8 us in every minute, and the slowest block of each minute was between 314 and
  317 us, so the timing did not drift.
- The slowest block took 319 us, 22 % of the 1451 us available.
- Each extra note adds about 19.8 us to the mean (straight-line fit, R2 above 0.9999).
- The design estimated a worst case of 200 us for this task. The mean agrees, but the slowest block
  is 60 % longer. With 319 us, the utilisation of the three periodic tasks rises from about 0.22 to
  about 0.31, still below the Liu and Layland bound of 0.78 for three tasks.

## Comparison: 6 blocks of 32 samples (commit `ce05a6a`)

I repeated the short test with smaller blocks. The queue still holds 4.35 ms of sound, so the
protection against gaps is the same, but the calculated foot-to-sound delay falls by 0.7 ms.

| 8 notes sounding | 3 x 64 (design) | 6 x 32 |
|---|---|---|
| Time limit per block (us) | 1451 | 725 |
| Mean (us) | 178.0 | 89.9 |
| Slowest, sweep (us) | 319 | 207 |
| Slowest, share of limit | 22 % | 29 % |
| Slowest, storm (us) | 239 | 142 |
| CPU load, sweep | 14.9 % | 16.4 % |
| Underruns, late notes (all phases) | 0, 0 | 0, 0 |
| Calculated foot to sound (ms) | 8.7 | 8.0 |

Decision: keep 3 x 64 for now, because it already meets the 10 ms target on paper and leaves the
larger timing margin. 6 x 32 is the first fallback if the measured delay is above 10 ms.

## Evidence files

- `log_2026-12-24_short.txt`: excerpt of the serial output from the first run (boot summary and every RESULT line)
- `log_2026-12-24_3x64_full.txt`: full serial output of the second run, with the soak
- `log_2026-12-24_6x32_short.txt`: excerpt of the 6 x 32 run

## Notes and follow-up

- Only the mixer and I2S output ran. The I2C polling and button tasks were not present, so this is
  not yet the full system load. Their times above are still estimates.
- This is the time to compute the sound, not the delay from foot to sound.
- No amplifier was connected, so nothing was listened to.
- The 6 x 32 option has only had the short test. Run the 60-minute soak on it if the design changes to it.

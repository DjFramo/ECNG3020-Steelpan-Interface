# Changelog

Milestones are git tags. Newest first.

## Unreleased

### Added (16 Dec 2026)
- Hub components: `hub_board` (pin map, safe start-up), `audio_out` (I2S, 44.1 kHz,
  3 x 64-frame DMA ring), `sample_store` (memory-mapped samples partition).
- Bring-up tests B01 to B04 (Verification and Test Plan H-T01 to H-T07).
- `steelpan_hub` Phase 1: 8-voice mixer with fixed-delay scheduling (F-22);
  buttons stand in for tiles.
- `shared/protocol/tile_protocol.h`: hub-to-tile I2C reply format.
- `tools/check_samples.py`.
- CI build of every hub project.

All hub code builds with ESP-IDF v6.1.1. None of it has run on hardware yet.

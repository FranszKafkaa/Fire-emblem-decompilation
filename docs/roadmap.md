# Native Decomp Roadmap

## Goal

Build a native C++ implementation of the Fire Emblem GBA runtime. The ROM is used as a local reference input while behavior and data formats are progressively documented and reimplemented.

The primary user-facing target is an SDL2 desktop application. The user supplies their own ROM through the app, then the project validates it and runs extraction/decompilation steps locally.

## Milestone 0: ROM identity

- [x] Parse the GBA header.
- [x] Validate Nintendo logo and header checksum.
- [x] Record version-specific identifiers for `AE7E01 Rev.0`.
- [x] Add an automatic target-ROM check for the expected local ROM.
- [x] Keep ROM and extracted copyrighted blobs out of source control.

## Milestone 1: data discovery tools

- [x] Add binary readers for little-endian primitive values and pointer tables.
- [x] Add repeatable pointer-run export to JSON under `data/derived/`.
- [x] Add initial SDL2 window with ROM drag-and-drop validation.
- [x] Add candidate table probing with byte previews and simple heuristics.
- [x] Add ranked candidate output for prioritizing non-code pointer tables.
- [x] Add stdout-only full-ROM pointer ranking reports so temporary JSON is not required.
- [x] Export first identified engine data arrays to JSON.
- [x] Add a repeatable `known-tables` export path for promoted derived data.
- [x] Add `verify-known-tables` checks for promoted derived data.
- [x] Add GBA LZ77 decompression and scan/inspect tooling.
- [x] Add safe LZ77 block summaries without dumping raw decompressed assets.
- [x] Add safe tile-oriented summaries for LZ77 blocks.
- [x] Add BGR555 palette summaries and palette candidate scanning.
- [x] Add pointer-reference search for tying assets back to tables/routines.
- [x] Add arbitrary `u32` search for RAM/VRAM/PALRAM/IO literal references.
- [x] Add safe linear pointer-table summaries for classifying ranked table ranges.
- [x] Add safe structured pointer-table summaries for testing entry-stride/layout hypotheses.
- [x] Add simple Thumb-window inspection for references and literal pools.
- [x] Resolve Thumb `ldr-literal` values to expose ROM/RAM/VRAM references in nearby routines.
- [x] Resolve Thumb `BL` targets in inspection windows.
- [x] Add basic Thumb operand details for tracing asset-table argument flow.
- [x] Add minimal ARM-window inspection for Thumb-to-ARM stubs.
- [x] Add safe graphics asset table summaries without dumping asset payloads.
- [x] Add routine notes for BIOS wrappers and first graphics-loading helper candidates.
- [x] Find and document known table ranges for the target ROM.
- [x] Export extracted metadata to neutral text formats under `data/derived/`.
- [x] Add repeatable checks so extraction results are stable.
- [x] Add a single safe Milestone 1 CLI report command.

The CLI tools are implementation helpers. Decompilation workflows should move behind the SDL app as they stabilize.

Milestone 1 leaves three CLI tiers:

| Tier | Commands | Purpose | SDL migration priority |
| --- | --- | --- | --- |
| Stable workflow | `fe_dump header`, `fe_dump check-target`, `fe_extract known-tables`, `fe_extract verify-known-tables`, `fe_extract milestone1-report` | Validate the user ROM, regenerate promoted metadata, and report current discovery coverage. | first |
| Safe analysis reports | `rank-pointer-runs-report`, `lz77-info`, `lz77-summary`, `lz77-tile-summary`, `scan-lz77`, `palette-summary`, `scan-palettes`, `find-ptr`, `find-u32`, `ptr-table-summary`, `ptr-struct-summary`, `asset-table` | Inspect ROM structure without writing extracted asset payloads. | second |
| Scratch/manual helpers | `dump`, `ptr`, `scan-ptrs`, `pointer-runs`, `table-probe`, `rank-pointer-runs`, `u16-array`, `thumb-window`, `arm-window` | Manual reverse-engineering probes, temporary JSON generation, and low-level code inspection. | keep CLI-only until a specific app workflow needs them |

The first SDL-facing decompilation workflow should wrap `milestone1-report` and `known-tables`: the user chooses a ROM, the app validates the target, regenerates promoted metadata, verifies it, and shows the safe report. Low-level probe commands remain CLI tools until their outputs become stable native data contracts.

## Milestone 2: engine model

- [x] Define first native C++ models for units, weapons, terrain, stat blocks, and battle stats.
- [x] Start with pure logic and tests before renderer work.
- [x] Define first native C++ models for classes, items, maps, chapters, and terrain catalogs.
- [x] Load the first promoted metadata fixture into an engine-facing data contract.
- [x] Load the first promoted numeric data fixtures into engine-facing data contracts.
- [x] Add catalog lookup helpers for native engine definitions.
- [x] Validate native loaders against promoted `AE7E01 Rev.0` fixtures.
- [x] Validate combat calculations against documented GBA rule examples.

Milestone 2 closes with a pure, renderer-independent engine core. Character, class, item, and map values are still placeholder/native definitions until the matching gameplay tables are identified and promoted from the ROM. The next milestone can consume these contracts from SDL without moving game rules into the frontend.

## Milestone 3: native presentation

- [x] Add a platform layer for window and drag-and-drop input.
- [x] Move stable ROM validation and promoted-data loading behind the SDL app.
- [x] Keep the SDL-facing ROM workflow testable outside SDL.
- [x] Add text rendering for status labels and errors.
- [x] Add a native file-picker/open-ROM control.
- [x] Add a user-triggered safe verification action for promoted data.
- [x] Add a user-triggered safe report summary for the SDL app.
- [ ] Render maps, sprites, text windows, and menus from native data.
- [x] Keep game rules independent from the renderer.
- [x] Add initial UI status panels for ROM, metadata, and fixture loading.
- [x] Add UI status panels for extraction/verification results before exposing lower-level analysis tools.
- [x] Add explicit UI states for wrong ROM, missing data, metadata mismatch, and fixture mismatch.
- [x] Split SDL dashboard drawing into reusable helpers for buttons, panels, status cards, and bitmap text.

## Milestone 4: playable vertical slice

- Load one chapter in a native window.
- Move cursor and units.
- Resolve basic combat.
- Save and reload native state.

## Milestone 5: gameplay systems

- Implement turn flow and phase transitions.
- Implement movement range and terrain movement cost.
- Implement inventory, weapon uses, item use, and trade/drop basics.
- Implement experience, level-up, and growth logic.
- Implement death/retreat handling and chapter objective resolution.
- Add enemy AI sufficient for the first playable chapter slice.

## Milestone 6: data completeness

- Decode and promote character, class, item, chapter, and map tables.
- Decode and promote terrain, movement, deployment, and unit placement data.
- Decode text tables and basic message formatting.
- Decode event/script entry points needed for chapter flow.
- Promote palettes, tiles, tilemaps, portraits, and sprites through safe metadata-first workflows.
- Keep copyrighted raw asset payloads out of git while preserving reproducible extraction.

## Milestone 7: presentation parity

- Render native menus, text boxes, map cursor, and battle forecast.
- Render portraits, map sprites, terrain info, and unit panels.
- Add audio and music playback through native assets/cache.
- Add map animation and simplified combat animation support.
- Add accessibility/debug overlays for native state inspection.

## Milestone 8: campaign runtime

- Support multiple chapters and chapter transitions.
- Implement event scripting coverage for core campaign flow.
- Implement shops, armories, villages, chests, doors, and keys.
- Implement supports and other persistent progression systems.
- Implement a complete native save format and migration strategy.

## Milestone 9: packaging and distribution

- Package the SDL app for target desktop platforms.
- Persist ROM selection and derived-data cache location.
- Add user-facing logs and safe report export.
- Add platform-specific file picker backends where needed.
- Add release build checks and reproducible build notes.

## Notes

This is a long-running reverse-engineering project. The early repository should prioritize reproducible tools and clean data contracts over trying to boot the whole game at once.

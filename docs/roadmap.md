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
- Find and document known table ranges for the target ROM.
- Export extracted metadata to neutral text formats under `data/derived/`.
- Add repeatable checks so extraction results are stable.

The CLI tools are implementation helpers. Decompilation workflows should move behind the SDL app as they stabilize.

Initial tooling now exists through `fe_dump`:

- `header` validates the local ROM identity.
- `dump` prints a hexadecimal/ASCII view of any ROM range.
- `ptr` reads one or more 32-bit values and resolves GBA ROM pointers.
- `scan-ptrs` searches ranges for runs of valid ROM pointers, which is useful for finding candidate tables.
- `fe_extract pointer-runs` writes those candidates to JSON for repeatable analysis.
- `fe_extract table-probe` samples candidate table targets and records byte previews plus LZ77/Thumb-code heuristics.

## Milestone 2: engine model

- Define native C++ models for units, classes, items, maps, chapters, terrain, and battle stats.
- Start with pure logic and tests before renderer work.
- Validate calculations against known in-game examples.

## Milestone 3: native presentation

- Add a platform layer for window, input, audio, and timing.
- Render maps, sprites, text windows, and menus from native data.
- Keep game rules independent from the renderer.

## Milestone 4: playable vertical slice

- Load one chapter in a native window.
- Move cursor and units.
- Resolve basic combat.
- Save and reload native state.

## Notes

This is a long-running reverse-engineering project. The early repository should prioritize reproducible tools and clean data contracts over trying to boot the whole game at once.

# Fire Emblem GBA Native Decomp Workspace

This repository is a C++ workspace for incrementally studying and reimplementing the GBA Fire Emblem engine so it can eventually run natively.

The current code does not emulate the GBA and does not yet run the game. It starts with a small, testable foundation: load a local `.gba` file, parse the official GBA header, and validate basic ROM metadata.

## Legal boundary

Do not commit ROM files or extracted copyrighted assets. Keep your own legally obtained ROM in the workspace locally. The `.gitignore` already excludes `*.gba`.

## Build

```sh
cmake -S . -B build
cmake --build build
```

## Run the SDL2 app

```sh
./build/fe_native
```

Click `OPEN ROM`, press `O`, or drag your local `.gba` file into the window. The app validates the target ROM, loads promoted metadata, and loads the promoted engine trig fixtures from `data/derived/`.
After a valid ROM is loaded, click `VERIFY` or press `V` to compare promoted fixture values against the ROM bytes.
Click `REPORT` or press `R` to generate the SDL-facing safe report summary.

You can also launch it with a ROM path:

```sh
./build/fe_native "Fire Emblem (USA, Australia).gba"
```

Expected first milestone for the local ROM:

- title: `FIREEMBLEME`
- game code: `AE7E`
- product code: `AE7E01`
- size: `16777216 bytes`
- valid Nintendo logo: `yes`
- valid header checksum: `yes`
- expected target rom: `yes`

## Milestone 1 CLI report

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" milestone1-report data/derived
```

This is the main safe CLI workflow for the completed Milestone 1. It validates promoted derived data, reports full-ROM pointer ranking coverage, and summarizes documented candidate ranges without dumping assets.

The CLI tools are development helpers for checking what the SDL app is doing internally. Stable workflows should move behind the SDL app as they become user-facing.

## Engine model tests

Milestone 2 implements the first native engine model in `fe_core`, independent of SDL:

```sh
./build/fe_engine_tests
./build/fe_app_tests
ctest --test-dir build --output-on-failure
```

The tests cover native data contracts, promoted fixture loading, catalog lookup, stat/unit logic, map/chapter helpers, app ROM workflow loading, and the first pure combat/forecast calculations.

## Useful CLI commands

`fe_dump` accepts either file offsets or GBA ROM addresses such as `0x08000000`.

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" header
./build/fe_dump "Fire Emblem (USA, Australia).gba" check-target
./build/fe_dump "Fire Emblem (USA, Australia).gba" dump 0xA0 0x20
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0x08000000 4
./build/fe_dump "Fire Emblem (USA, Australia).gba" scan-ptrs 0x08000000 0x100000 8
```

Export a repeatable JSON scan:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" pointer-runs 0x08000000 0x100000 8 data/derived/pointer_runs_08000000_08100000.json
```

Probe a candidate pointer table:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" table-probe 0x008618 131 16 32 data/derived/probe_008618.json
```

Rank pointer-table candidates without writing temporary JSON:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs-report 0x08000000 0x1000000 8 16 32 30
```

Export a little-endian `u16` array:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" u16-array 0x0C5A48 64 engine_trig_sine_quarter_u12 data/derived/engine_trig_sine_quarter_u12.json
```

Regenerate all promoted derived data and metadata:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" known-tables data/derived
```

Verify promoted derived data against the local ROM:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" verify-known-tables data/derived
```

Inspect GBA LZ77-compressed data:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-info 0x0CCD24
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-summary 0x0CCD24
./build/fe_extract "Fire Emblem (USA, Australia).gba" lz77-tile-summary 0x0CCD24
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-lz77 0x08000000 0x1000000 0x100
```

Inspect GBA BGR555 palette candidates:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" palette-summary 0x0CCCE2 16
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-palettes 0x0CCC00 0x140 16 16 1
```

Find references to a ROM pointer:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0CCD24 0x08000000 0x1000000 4
```

Find arbitrary 32-bit constants such as RAM, VRAM, PALRAM, or IO addresses:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-u32 0x02022860 0x08000000 0x1000000 4
```

Summarize a linear ROM pointer table without writing temporary JSON:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-table-summary 0xBA2084 102 12
```

Summarize a structured pointer table hypothesis by slot:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-struct-summary 0xC9C9CC 49 5 5
```

Inspect a candidate graphics asset table without dumping assets:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" asset-table 0xB91588 16
```

Inspect a Thumb code/literal-pool window:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x00B820 48
```

For Thumb `ldr-literal` instructions, the tool resolves the PC-relative literal address
and classifies the loaded value as ROM, EWRAM, IWRAM, VRAM, PALRAM, OAM, IO, or generic
literal when possible. It also resolves Thumb `BL` targets and prints basic operand details
for common register, branch, and memory instructions.

Inspect an ARM code window:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" arm-window 0x0C57B8 8
```

## Project direction

The practical route is incremental:

1. Identify ROM version and build reliable extraction tools.
2. Extract structured data tables such as text, maps, units, items, classes, palettes, tiles, and scripts.
3. Reimplement engine systems in native C++ while using extracted data as fixtures.
4. Replace ROM-coupled behavior with documented native data formats.
5. Add a renderer/audio/input layer once enough engine behavior exists to show scenes.

See [docs/roadmap.md](docs/roadmap.md) for the working plan.
See [docs/routines.md](docs/routines.md) for named routine evidence discovered during Milestone 1.
See [docs/milestone2.md](docs/milestone2.md) for the native engine model notes.

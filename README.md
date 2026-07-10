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

Drag your local `.gba` file into the window. The app validates the target ROM and runs the initial pointer-run scan in memory.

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

## Inspect the ROM from the CLI

```sh
./build/fe_dump "Fire Emblem (USA, Australia).gba" header
```

The CLI tools are development helpers for checking what the SDL app is doing internally.

## Dump ROM data

The `fe_dump` tool is the first reverse-engineering utility. It accepts either file offsets or GBA ROM addresses such as `0x08000000`.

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

## Project direction

The practical route is incremental:

1. Identify ROM version and build reliable extraction tools.
2. Extract structured data tables such as text, maps, units, items, classes, palettes, tiles, and scripts.
3. Reimplement engine systems in native C++ while using extracted data as fixtures.
4. Replace ROM-coupled behavior with documented native data formats.
5. Add a renderer/audio/input layer once enough engine behavior exists to show scenes.

See [docs/roadmap.md](docs/roadmap.md) for the working plan.

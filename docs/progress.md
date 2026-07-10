# Progress

## Current State

Target ROM:

- `AE7E01 Rev.0`
- Size: `16777216` bytes (`0x1000000`)
- FNV-1a 64: `0xF1194373E24C9BF0`

Milestone status:

- Milestone 0: complete
- Milestone 1: complete
- Milestone 2: complete, native data contracts and pure combat model implemented
- Milestone 3: in progress, SDL app now loads stable promoted engine data

## Scan Coverage

| Area | Command family | Range | Bytes | ROM coverage | Status |
| --- | --- | --- | ---: | ---: | --- |
| ROM identity | `header`, `check-target` | header | `0xC0` | tiny | complete |
| Pointer runs JSON export | `pointer-runs`, `rank-pointer-runs` | `0x000000..0x100000` | `1048576` | `6.25%` | partial, temporary JSON only |
| Pointer runs report | `rank-pointer-runs-report` | `0x000000..0x1000000` | `16777216` | `100%` | full report done |
| LZ77 blocks | `scan-lz77` | `0x000000..0x1000000` | `16777216` | `100%` | initial full scan done |
| Palette candidates | `scan-palettes` | local windows | hundreds of bytes each | `<0.01%` each | targeted only |

## Confirmed Derived Data

These are small, promoted data exports that may be versioned:

| Name | Offset | Address | Type | Count | File |
| --- | --- | --- | --- | ---: | --- |
| `engine_trig_sine_quarter_u12` | `0x0C5A48` | `0x080C5A48` | `u16_le` | 64 | `data/derived/engine_trig_sine_quarter_u12.json` |
| `engine_trig_cosine_quarter_u12` | `0x0C5AC8` | `0x080C5AC8` | `u16_le` | 64 | `data/derived/engine_trig_cosine_quarter_u12.json` |
| `known_metadata` | n/a | n/a | metadata manifest | n/a | `data/derived/known_metadata.json` |

Verification command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" verify-known-tables data/derived
```

Full Milestone 1 report command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" milestone1-report data/derived
```

Current verification result:

```text
engine_trig_sine_quarter_u12.json: ok
engine_trig_cosine_quarter_u12.json: ok
known_metadata.json: ok
result: ok
```

Engine fixture coverage:

- `fe::engine::ProjectMetadata` loads `known_metadata.json`.
- `fe::engine::U16TableFixture` loads promoted `u16_le` arrays.
- `fe::engine::QuarterTrigTables` loads and validates the promoted quarter-wave sine/cosine pair.
- Engine tests assert target identity, table sizes, representative values, monotonic sine/cosine shape, and fixture metadata.

Milestone 2 engine coverage:

- Native models exist for stats, growths, classes, characters, units, items, weapons, terrain, maps, chapters, battle stats, combat forecasts, metadata fixtures, and numeric table fixtures.
- Pure combat logic covers burden, attack speed, attack, defense/resistance, hit, avoid, crit, crit avoid, displayed hit/crit, follow-up checks, physical weapon triangle, and magic triangle.
- The model remains independent from SDL and CLI tools.
- Real gameplay tables for characters/classes/items/maps are not decoded yet; that remains data-discovery work feeding later milestones.

## SDL App Work

Current Milestone 3 SDL flow:

- Click `OPEN ROM`, press `O`, drag-and-drop, or launch with a ROM path.
- Click `VERIFY` or press `V` after loading a valid ROM.
- Click `REPORT` or press `R` after loading a valid ROM.
- Validate target ROM identity.
- Load `data/derived/known_metadata.json`.
- Load promoted trig fixtures through `fe::engine::QuarterTrigTables`.
- Compare fixture target IDs and hashes against the selected ROM.
- Display ROM, metadata, and fixture status using SDL-rendered labels and status bars.
- Show selected filename, target ID, ROM size, FNV-1a hash, known table count, fixture count, and current error/status message in the window.
- Use a cleaner SDL dashboard layout with top actions, ROM input details, promoted-data summary, and status cards.
- Keep the ROM/metadata/fixture workflow in `fe::app::load_rom_workflow`, outside SDL, with `fe_app_tests` coverage.
- Keep SDL dashboard drawing in `fe::app::draw_dashboard`, outside `main.cpp`, so the app lifecycle and frontend rendering can evolve separately.
- Reuse internal SDL UI helpers for buttons, panels, status cards, and bitmap text.
- Classify user-facing failures as wrong ROM, missing promoted data, metadata mismatch, fixture mismatch, verification mismatch, report mismatch, or read error.
- Use a macOS native file picker for the visible open-ROM control; other platforms can still use drag-and-drop or argv paths.
- Verify promoted `u16_le` fixture values directly against ROM bytes without calling the CLI.
- Generate a safe native report summary with promoted-data status, full-ROM pointer-run scan coverage, and pointer-run count.

This removed the old SDL-side initial pointer scan from the user workflow. Pointer scanning remains a CLI helper until a stable user-facing workflow needs it.

Current Milestone 1 report result:

```text
milestone: 1
status: complete
ranked runs: 592
result: ok
```

## Temporary Analysis Policy

Do not commit temporary analysis JSON:

- `data/derived/pointer_runs_*.json`
- `data/derived/ranked_pointer_runs_*.json`
- `data/derived/probe_*.json`

These are ignored by `.gitignore`.

## Pointer Table Work

Initial pointer JSON export covered only the first `1 MiB`:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs 0x08000000 0x100000 8 16 32 data/derived/ranked_pointer_runs_08000000_08100000.json
```

Coverage:

```text
0x100000 / 0x1000000 = 6.25%
```

The full ROM has now been ranked with an stdout-only report, avoiding temporary JSON artifacts:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" rank-pointer-runs-report 0x08000000 0x1000000 8 16 32 30
```

Coverage:

```text
0x1000000 / 0x1000000 = 100%
```

Result:

```text
total ranked runs: 592
top count: 30
```

Important conclusions:

- Large early candidates like `0x008618`, `0x00A150`, `0x083DAC`, and `0x088438` look like Thumb dispatch/code pointer tables.
- Candidate `0x0B9B10` led to engine numeric tables, including the confirmed trig lookup tables.
- The full-ROM report moves the pointer-table discovery coverage to `100%` without adding generated ranking JSON to git.
- The strongest full-ROM asset-table candidates are clustered in late-ROM regions such as `0xB901B0`, `0xCF6658`, `0xC9C9CC`, `0xBA2084`, and the already investigated graphics-table family around `0xB91588`/`0xBA****`.
- `ptr-table-summary` now classifies linear pointer tables without generating temporary JSON.
- Several top full-ROM candidates have been classified as asset-oriented pointer tables or fixed-record indices.

Remaining:

- Avoid committing ranking/probe outputs.
- Promote only small, documented, non-asset data.
- Continue classifying the remaining full-ROM ranked pointer runs into code dispatch tables, graphics asset tables, text/script tables, and other engine metadata.

## LZ77 Work

Full-ROM LZ77 scan has been run:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-lz77 0x08000000 0x1000000 0x100
```

Coverage:

```text
100%
```

Notable candidates:

| Offset | Address | Compressed | Decompressed | Current hypothesis |
| --- | --- | ---: | ---: | --- |
| `0x0CCD24` | `0x080CCD24` | 15058 | 20480 | compressed graphics/tile-like data |
| `0x0D0DAC` | `0x080D0DAC` | 14964 | 20480 | compressed graphics/tile-like data |
| `0x0D4DD4` | `0x080D4DD4` | 13527 | 20480 | compressed graphics/tile-like data |
| `0x0D8960` | `0x080D8960` | 13013 | 20480 | compressed graphics/tile-like data |
| `0x0DC5EC` | `0x080DC5EC` | 13687 | 20480 | compressed graphics/tile-like data |

Tile summaries suggest the first three blocks fit both:

- `640` 4bpp tiles
- `320` 8bpp tiles

Current conclusion:

- These are very likely graphics/tile-like blocks.
- Do not export or commit decompressed asset dumps.
- Need palette/reference/load-context evidence before classifying.

## Palette Work

Targeted palette scans have covered only small local windows near graphics candidates.

Useful command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" scan-palettes 0x0CCC00 0x140 16 16 1
```

Candidate palettes:

| Offset | Address | Colors | Unique | Notes |
| --- | --- | ---: | ---: | --- |
| `0x0CCCE2` | `0x080CCCE2` | 16 | 16 | immediately before LZ77 block `0x0CCD24` |
| `0x0CBEA2` | `0x080CBEA2` | 16 | 16 | nearby graphics-region candidate |
| `0x0DC20C` | `0x080DC20C` | 16 | 16 | palette sequence before `0x0DC5EC` |
| `0x0DC22C` | `0x080DC22C` | 16 | 16 | palette sequence before `0x0DC5EC` |
| `0x0DC24C` | `0x080DC24C` | 16 | 16 | palette sequence before `0x0DC5EC` |
| `0x0DC2EA` | `0x080DC2EA` | 16 | 16 | candidate before `0x0DC5EC` |

Current conclusion:

- Nearby 16-color BGR555 palettes make the 4bpp hypothesis stronger.
- Still not confirmed until tied to a graphics block by pointer/reference/load routine.

## Reference Work

Pointer-reference search has linked several LZ77 graphics candidates to a table region near `0xB91588`.

Useful command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" find-ptr 0x0CCD24 0x08000000 0x1000000 4
```

Important references:

| Target | References | Meaning |
| --- | --- | --- |
| `0x080CCD24` | `0x08B91588` | first LZ77 graphics/tile-like block referenced by candidate asset table |
| `0x080D0DAC` | `0x08B91594` | second LZ77 graphics/tile-like block referenced by same table region |
| `0x080D4DD4` | `0x08B915A0`, `0x08B915AC` | repeated graphics block reference |
| `0x080D8960` | `0x08B915B8`, `0x08B915C4`, `0x08B915D0`, `0x08B915DC`, `0x08B915E8` | repeated graphics block reference |
| `0x080DC5EC` | `0x08B915F4` | graphics block reference |

Current conclusion:

- `0xB91588` is a strong candidate for a graphics/palette asset pointer table.
- The currently observed entry layout is 12 bytes: `slot0`, `slot1`, `slot2`.
- `slot0` points to a GBA LZ77 block that decompresses to `20480` bytes.
- `slot1` points to BGR555-like halfword data, but code flow sends it to `0x0800043C`, which behaves like a tilemap/TSA apply routine.
- `slot2` points to BGR555-like data and code flow sends it through `0x08001084`, which stages data into `0x02022860 + offset`.
- The raw bytes alone can make both `slot1` and `slot2` look palette-like; the consuming routine is the stronger classifier.

Useful command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" asset-table 0xB91588 80
```

Current `asset-table` sample:

| Sample | Entries | Slot0 LZ77 | Slot1/2 BGR555-like | Non-ROM | Unclassified |
| --- | ---: | ---: | ---: | ---: | ---: |
| `0xB91588`, first 80 entries | 80 | 80 | 160 | 0 | 0 |

Important first entries:

| Entry | Offset | Slot0 | Slot1 | Slot2 |
| ---: | --- | --- | --- | --- |
| 0 | `0xB91588` | `0x080CCD24` LZ77, 20480 bytes | `0x080D07F8` TSA/tilemap candidate | `0x080D0CAC` palette candidate |
| 1 | `0xB91594` | `0x080D0DAC` LZ77, 20480 bytes | `0x080D4820` TSA/tilemap candidate | `0x080D4CD4` palette candidate |
| 2 | `0xB915A0` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8760` palette candidate |
| 3 | `0xB915AC` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8860` palette candidate |

Argument-flow evidence from `thumb-window 0x00B820 40`:

| Code | Role |
| --- | --- |
| `0x0800B822..0x0800B826` | computes `entry_index * 12` |
| `0x0800B82A` | loads `slot0` into `r6` |
| `0x0800B83A..0x0800B83C` | passes `slot0` in `r0` to `0x08013168` for decompression/copy |
| `0x0800B842..0x0800B846` | loads `slot1` |
| `0x0800B840..0x0800B84C` | passes destination `0x02024460`, `slot1`, and screen-entry addend `0x8000` to `0x080C57B4` / `0x0800043C` |
| `0x0800B850..0x0800B854` | loads `slot2` |
| `0x0800B856..0x0800B85C` | passes `slot2` to `0x08001084` with destination offset `0x100` and transfer size `0x100` |

`slot2` staging evidence:

| Caller | Source | Destination offset into `0x02022860` | Byte count |
| --- | --- | ---: | ---: |
| `0x0800B85C` | `slot2` | `0x100` | `0x100` |
| `0x08010A18` | `slot2` | `0x100` | `word[obj+0x44] << 5` |
| `0x08010C38` | `slot2` | `0x000` | `word[obj+0x44] << 5` |

Palette flush evidence:

| Code | Role |
| --- | --- |
| `0x0800105C` | sets byte `0x0300000D` to `1` after staging copy |
| `0x08001070` | clears byte `0x0300000D` to `0` |
| `0x0800179C` | loads source `0x02022860` |
| `0x0800179E..0x080017A0` | builds destination `0x05000000` |
| `0x080017A2..0x080017A6` | calls `CpuFastSet` with transfer control/value `0x100` |

Current interpretation:

- `0x02022860` is a staging buffer used by several systems.
- For this graphics flow, `slot2` is staged there and at least the palette-sized region is later flushed to PALRAM (`0x05000000`).
- The first confirmed graphics-table path is:
  `slot2 -> 0x08001084 -> 0x02022860 + offset -> 0x0800179C -> 0x05000000`.
- The exact subdivision of the whole staging buffer still needs more mapping because `0x02022860` is referenced broadly.

`slot1` TSA/tilemap apply evidence:

| Caller | Destination | Source | Screen-entry addend |
| --- | --- | --- | --- |
| `0x0800B84C`, `0x0800B8D8` | `0x02024460` | `slot1` | `0x8000` |
| `0x080109FE` | `0x02024460` | `slot1` | `0x8000` |
| `0x08010C20` | `0x02023C60` | `slot1` | `0x0080` |

Current interpretation:

- `0x0800043C` reads source dimensions, then adds its third argument to each TSA/tilemap halfword before writing it.
- The third argument is best described as a BG screen-entry addend.
- `0x0080` is consistent with a tile-index base; `0x8000` is consistent with high BG screen-entry attribute bits.

## Full-ROM Ranked Table Classification

The new linear pointer-table summary command is:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-table-summary 0xBA2084 102 12
```

The structured pointer-table hypothesis command is:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" ptr-struct-summary 0xC9C9CC 49 5 5
```

Classified top candidates:

| Offset | Address | Count | Unique targets | Summary | Current classification |
| --- | --- | ---: | ---: | --- | --- |
| `0xB901B0` | `0x08B901B0` | 256 | 256 | `valid-rom=256`, mostly unclassified, targets increment like fixed-size records | 256-entry index into 72-byte record-like data near `0xB8B9B0`; needs record decoder |
| `0xCF6658` | `0x08CF6658` | 256 | 128 | mostly self/nearby pointers inside same range; BGR555 heuristic is likely misleading | pointer-ladder/metadata false positive for asset extraction |
| `0xC9C9CC` | `0x08C9C9CC` | 246 | 246 | `lz77=92`, `bgr555-like16=125`, `pointer-data=23` | mixed asset metadata table; likely structured entries, not a simple linear list |
| `0xBA2084` | `0x08BA2084` | 102 | 64 | `lz77=102`, sizes `1200`, `3072`, `5120`, `6144`, `7168` | linear list of compressed graphics/tile-like blocks |
| `0xBA2264` | `0x08BA2264` | 99 | 43 | `lz77=66`, `bgr555-like16=33` | mixed linear asset list; likely graphics plus palette-like targets |
| `0xBA49DC` | `0x08BA49DC` | 99 | 43 | same summary as `0xBA2264` | duplicate/alternate index for the same asset target family |
| `0xBA29D8` | `0x08BA29D8` | 88 | 63 | `lz77=88`, sizes `1200`, `3072`, `4096`, `5120`, `6144` | linear list of compressed graphics/tile-like blocks |
| `0xBDB3D0` | `0x08BDB3D0` | 69 | 27 | `lz77=46`, `bgr555-like16=23`, sizes `1200`, `8192` | mixed graphics/palette-like asset list |

Current conclusion:

- The ranking is now producing actionable table families, not just isolated candidates.
- Late-ROM `0xBA****` and `0xBD****` ranges are strong graphics/asset-table territory.
- `0xC9C9CC` is the next best target for structured-entry inference because it mixes large LZ77 graphics blocks, palette-like data, and nested pointer-data in a repeating pattern.
- `0xB901B0` should be treated separately as a fixed-record index candidate, not a graphics asset table.

Structured-layout evidence for `0xC9C9CC`:

- A `5` pointer / `20` byte hypothesis gives a useful repeating preview for the first entries:
  large LZ77 graphics, BGR555-like palette, secondary LZ77 graphics, small LZ77 metadata/tilemap-like block, then optional/unclassified or palette-like target.
- This is still a layout hypothesis, not a promoted native data contract.
- The table is documented in the neutral metadata manifest as `mixed_structured_asset_metadata_candidate`.

References to candidate table start `0x08B91588`:

| Offset | Address |
| --- | --- |
| `0x00B874` | `0x0800B874` |
| `0x00B900` | `0x0800B900` |
| `0x010A20` | `0x08010A20` |
| `0x010C40` | `0x08010C40` |

Thumb-window inspection shows these are literal pool entries near routines that also reference RAM/VRAM-like constants:

- `0x02024460`
- `0x02022860`
- `0x06008000`
- `0x06001000`

Resolved `ldr-literal` evidence:

| Instruction | Loaded register | Literal pool address | Loaded value | Classification |
| --- | --- | --- | --- | --- |
| `0x0800B820` | `r5` | `0x0800B874` | `0x08B91588` | ROM table pointer |
| `0x0800B8AC` | `r5` | `0x0800B900` | `0x08B91588` | ROM table pointer |
| `0x080109D6` | `r4` | `0x08010A20` | `0x08B91588` | ROM table pointer |
| `0x08010BFA` | `r4` | `0x08010C40` | `0x08B91588` | ROM table pointer |
| `0x080109E4` | `r1` | `0x08010A24` | `0x06008000` | VRAM |
| `0x08010C08` | `r1` | `0x08010C44` | `0x06001000` | VRAM |
| `0x0800B840` | `r0` | `0x0800B878` | `0x02024460` | EWRAM |
| `0x0800B866` | `r1` | `0x0800B87C` | `0x02022860` | EWRAM |

Nearby resolved `BL` targets:

| Caller | Target | Current note |
| --- | --- | --- |
| `0x0800B82E`, `0x0800B8BA` | `0x08001398` | helper near IWRAM/system-state access |
| `0x0800B83C`, `0x0800B8C8`, `0x080109E6`, `0x08010C0A` | `0x08013168` | shared helper using table `0x08B928BC`; exact role unknown |
| `0x0800B84C`, `0x0800B8D8`, `0x080109FE`, `0x08010C20` | `0x080C57B4` | Thumb-to-ARM stub; ARM branch at `0x080C57B8` targets `0x0800043C` |
| `0x0800B85C`, `0x0800B8E8`, `0x08010A18`, `0x08010C38` | `0x08001084` | stages data into `0x02022860 + offset` using `CpuSet`/`CpuFastSet` |
| `0x0800B862`, `0x0800B8EE` | `0x08000FFC` | helper near early engine/runtime code |

ARM stub evidence:

| Offset | Word | Classification | Target / note |
| --- | --- | --- | --- |
| `0x0C57B8` | `0xEAFCEB1F` | `b` | targets `0x0800043C` |
| `0x00043C` | `0xE92D00F0` | `stm` | ARM routine prologue |
| `0x000474` | `0x5AFFFFF8` | `b` | loop to `0x0800045C` |
| `0x000484` | `0x5AFFFFF3` | `b` | loop to `0x08000458` |
| `0x00048C` | `0xE12FFF1E` | `bx` | return via register |

This strengthens the hypothesis that `0x08B91588` is consumed by graphics-loading routines.

## Routine Work

Routine notes are tracked in `docs/routines.md`.

Current named/working-name routines:

| Address | Working name | Current confidence | Evidence |
| --- | --- | --- | --- |
| `0x08013168` | `dispatch_decompress_or_copy` | high | loads `0x08B928BC`, selects a function pointer, table includes BIOS decompression wrappers |
| `0x0800043C` | `apply_tsa_with_screen_entry_addend` | high | reads dimensions with `ldrb`, loops over `ldrh`/`strh`, adds caller-provided screen-entry addend |
| `0x08001084` | `copy_to_ewram_02022860` | medium-high | copies source to `0x02022860 + offset`, calls `CpuSet`/`CpuFastSet`, then marks `0x0300000D` |
| `0x0800179C` | `flush_palette_staging_to_palram` | high | copies `0x02022860` to `0x05000000` via `CpuFastSet` |
| `0x08001398` | `read_runtime_state_bits` | low-medium | shifts/masks runtime state and is called near graphics-loading flow |

Confirmed BIOS wrapper evidence:

| Wrapper | BIOS call |
| --- | --- |
| `0x080BFA0C` | `CpuFastSet` |
| `0x080BFA10` | `CpuSet` |
| `0x080BFA20` | `HuffUnComp` |
| `0x080BFA24` | `LZ77UnCompVram` |
| `0x080BFA28` | `LZ77UnCompWram` |
| `0x080BFA38` | `RLUnCompVram` |
| `0x080BFA3C` | `RLUnCompWram` |

## Milestone 2 Work

Initial engine module:

- `include/fe/engine/combat.hpp`
- `include/fe/engine/catalog.hpp`
- `include/fe/engine/metadata.hpp`
- `src/engine_catalog.cpp`
- `src/engine_combat.cpp`
- `src/engine_metadata.cpp`
- `tests/engine_combat_tests.cpp`

Current native model surface:

| Model | Status | Notes |
| --- | --- | --- |
| `StatBlock` | started | HP, strength, skill, speed, luck, defense, resistance, constitution, move |
| `GrowthRates` | started | character growth percent fields |
| `ClassDefinition` | started | class id, name, bases, caps, promotion bonus id |
| `CharacterDefinition` | started | character id, class id, base level, bases, growths |
| `Unit` | started | name, level, stats, current HP |
| `Weapon` | started | might, hit, weight, crit, range, physical/magical damage type |
| `ItemDefinition` | started | item id, name, kind, optional weapon, uses, price |
| `InventorySlot` | started | item id plus remaining uses |
| `Terrain` | started | defense, avoid, healing percent |
| `TerrainDefinition` | started | terrain id, movement cost, terrain bonuses |
| `MapDefinition` | started | map id, size, row-major terrain tiles |
| `ChapterDefinition` | started | chapter id, map id, player character ids |
| `BattleStats` | started | attack, defense, attack speed, hit, avoid, crit, damage |
| `CombatForecast` | started | attacker/defender battle stats, displayed hit/crit, follow-up flags |
| `GameCatalog` | started | id lookup for classes, characters, items, terrain, maps, chapters |
| `ProjectMetadata` | started | engine-facing contract for `known_metadata.json` |

Current pure calculations:

- weapon burden
- attack speed
- attack power
- physical/magical defense selection
- hit
- avoid using defender equipped weapon
- crit
- raw non-negative damage
- stat addition and caps
- unit instantiation from character/class definitions
- item weapon classification and default uses
- map bounds, row-major tile indexing, and tile lookup
- catalog lookup by id
- `known_metadata.json` loading and range/table lookup
- displayed hit and crit
- follow-up checks from attack speed difference

Verification:

```sh
cmake --build build
./build/fe_engine_tests
ctest --test-dir build --output-on-failure
```

Current result:

```text
engine combat tests passed
100% tests passed, 0 tests failed out of 1
```

## Next Steps

Milestone 2 is now active:

1. Add class and item/weapon catalog models separate from live unit state.
2. Add map/chapter/terrain data structures before renderer work.
3. Validate combat formulas against known in-game examples from the target ROM.
4. Infer enough of `0xC9C9CC` or `0xB901B0` to support a concrete engine data fixture.
5. Keep renderer/SDL integration behind pure engine tests.

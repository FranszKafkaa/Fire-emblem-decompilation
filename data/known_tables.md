# Known Tables

This file tracks ROM ranges that have been investigated enough to name. Keep uncertain ranges in `docs/annotations.md` until they have evidence.

## Target ROM

- Target: `AE7E01 Rev.0`
- Title: `FIREEMBLEME`
- Size: `16777216` bytes
- FNV-1a 64: `0xF1194373E24C9BF0`

## Engine Data Tables

| Name | Offset | Address | Type | Count | Evidence | Notes |
| --- | --- | --- | --- | ---: | --- | --- |
| `engine_trig_sine_quarter_u12` | `0x0C5A48` | `0x080C5A48` | `u16_le` | 64 | `data/derived/engine_trig_sine_quarter_u12.json` | Quarter sine lookup, scaled near `0x1000` |
| `engine_trig_cosine_quarter_u12` | `0x0C5AC8` | `0x080C5AC8` | `u16_le` | 64 | `data/derived/engine_trig_cosine_quarter_u12.json` | Quarter cosine lookup, scaled near `0x1000` |

## Candidate Ranking

| Rank | Offset | Address | Count | Score | Evidence | Notes |
| ---: | --- | --- | ---: | ---: | --- | --- |
| 1 | `0x0B9B10` | `0x080B9B10` | 9 | 100.0 | `data/derived/probe_0B9B10.json` | Points to engine numeric tables including trig arrays |
| 2 | `0x087430` | `0x08087430` | 9 | 100.0 | `data/derived/probe_087430.json` | Data candidate, not classified |
| 3 | `0x0827F4` | `0x080827F4` | 9 | 100.0 | `data/derived/probe_0827F4.json` | Data candidate, not classified |
| 4 | `0x083B64` | `0x08083B64` | 8 | 100.0 | `data/derived/probe_083B64.json` | Data candidate, not classified |
| 5 | `0x071284` | `0x08071284` | 11 | 98.3 | `data/derived/ranked_pointer_runs_08000000_08100000.json` | Data candidate, not classified |

## Compressed Data Candidates

These are valid GBA LZ77 blocks discovered by `fe_extract scan-lz77`. They are not promoted assets and should not be dumped/versioned directly.

| Offset | Address | Compressed | Decompressed | Entropy | Fit | Current classification |
| --- | --- | ---: | ---: | ---: | --- | --- |
| `0x0CCD24` | `0x080CCD24` | 15058 | 20480 | 6.078 | 640 4bpp tiles or 320 8bpp tiles | candidate compressed graphics/tilemap data |
| `0x0D0DAC` | `0x080D0DAC` | 14964 | 20480 | 6.473 | 640 4bpp tiles or 320 8bpp tiles | candidate compressed graphics/tilemap data |
| `0x0D4DD4` | `0x080D4DD4` | 13527 | 20480 | 5.689 | 640 4bpp tiles or 320 8bpp tiles | candidate compressed graphics/tilemap data |
| `0x0D8960` | `0x080D8960` | 13013 | 20480 | TBD | TBD | candidate compressed graphics/tilemap data |
| `0x0DC5EC` | `0x080DC5EC` | 13687 | 20480 | TBD | TBD | candidate compressed graphics/tilemap data |

Tile summaries for the first three blocks:

| Offset | 4bpp tiles | 4bpp unique | 4bpp blank | 4bpp palette indices | 8bpp tiles | 8bpp unique | 8bpp blank | 8bpp palette indices |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `0x0CCD24` | 640 | 603 | 38 | 16/16 | 320 | 303 | 18 | 211/256 |
| `0x0D0DAC` | 640 | 554 | 40 | 16/16 | 320 | 293 | 20 | 226/256 |
| `0x0D4DD4` | 640 | 537 | 104 | 16/16 | 320 | 269 | 52 | 226/256 |

## Palette Candidates

These are plausible BGR555 16-color palettes near compressed graphics candidates. They are not promoted known tables until linked to a specific graphics block or load routine.

| Offset | Address | Colors | Unique | Zero colors | High-bit set | Average RGB | Notes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| `0x0CCCE2` | `0x080CCCE2` | 16 | 16 | 1 | 0 | `174,126,87` | immediately before LZ77 block `0x0CCD24` |
| `0x0CBEA2` | `0x080CBEA2` | 16 | 16 | 1 | 0 | `130,133,123` | nearby graphics-region candidate |
| `0x0DC20C` | `0x080DC20C` | 16 | 16 | 1 | 0 | `54,83,164` | palette sequence before `0x0DC5EC` |
| `0x0DC22C` | `0x080DC22C` | 16 | 16 | 1 | 0 | `55,62,149` | palette sequence before `0x0DC5EC` |
| `0x0DC24C` | `0x080DC24C` | 16 | 16 | 1 | 0 | `43,69,148` | palette sequence before `0x0DC5EC` |
| `0x0DC2EA` | `0x080DC2EA` | 16 | 16 | 1 | 0 | `187,114,58` | candidate before `0x0DC5EC` |

## Asset Pointer Table Candidates

These tables have references to known compressed graphics candidates and nearby palette-like data. They are not promoted until the entry layout is understood.

| Offset | Address | Evidence | Current hypothesis |
| --- | --- | --- | --- |
| `0xB91588` | `0x08B91588` | `fe_extract asset-table 0xB91588 80` | candidate graphics/palette asset table with 12-byte entries |
| `0xBA2084` | `0x08BA2084` | `fe_extract ptr-table-summary 0xBA2084 102 12` | linear list of LZ77 graphics/tile-like block pointers; `102/102` are valid LZ77 |
| `0xBA2264` | `0x08BA2264` | `fe_extract ptr-table-summary 0xBA2264 99 12` | mixed linear asset list; `66` LZ77 and `33` BGR555-like targets |
| `0xBA49DC` | `0x08BA49DC` | `fe_extract ptr-table-summary 0xBA49DC 99 12` | duplicate/alternate mixed asset list with the same summary as `0xBA2264` |
| `0xBA29D8` | `0x08BA29D8` | `fe_extract ptr-table-summary 0xBA29D8 88 12` | linear list of LZ77 graphics/tile-like block pointers; `88/88` are valid LZ77 |
| `0xBDB3D0` | `0x08BDB3D0` | `fe_extract ptr-table-summary 0xBDB3D0 69 12` | mixed graphics/palette-like asset pointer list |
| `0xC9C9CC` | `0x08C9C9CC` | `fe_extract ptr-table-summary 0xC9C9CC 246 16`; `fe_extract ptr-struct-summary 0xC9C9CC 49 5 5` | mixed structured asset metadata table; 5-pointer stride is a useful current hypothesis, not final |

Other high-ranked pointer runs:

| Offset | Address | Evidence | Current hypothesis |
| --- | --- | --- | --- |
| `0xB901B0` | `0x08B901B0` | `fe_extract ptr-table-summary 0xB901B0 256 16` | 256-entry index into unique fixed-size record-like targets near `0xB8B9B0`; not yet decoded |
| `0xCF6658` | `0x08CF6658` | `fe_extract ptr-table-summary 0xCF6658 256 16` | self/nearby pointer ladder; likely metadata false positive for asset extraction |

## Promoted Metadata Manifest

`data/derived/known_metadata.json` is generated by `fe_extract known-tables`. It records:

- target ROM identity
- promoted small data tables
- documented candidate ranges that are useful for future native model work

It intentionally stores metadata only. It does not contain ROM bytes, decompressed graphics, palettes, text, maps, or other direct asset payloads.

Observed candidate entry layout:

| Slot | Offset in entry | Type | Evidence |
| --- | ---: | --- | --- |
| `slot0` | `+0x00` | GBA LZ77 graphics/tile-like block pointer | first 80 sampled entries all decompress to `20480` bytes |
| `slot1` | `+0x04` | TSA/tilemap-like pointer | raw data is BGR555-like, but code passes it to `0x0800043C` TSA apply routine with a screen-entry addend |
| `slot2` | `+0x08` | palette/attribute-like pointer | raw data is BGR555-like; code passes it to `0x08001084`, which stages it into `0x02022860 + offset`; confirmed path later flushes `0x02022860` to PALRAM |

The first 80 sampled entries produce `80` LZ77 pointers and `160` BGR555-like pointers. No non-ROM or unclassified slots remain with the current heuristic. The consuming code gives the stronger role classification: `slot1` behaves like TSA/tilemap data, while `slot2` behaves like palette/attribute-like staged data.

References to candidate table start `0x08B91588`:

| Offset | Address |
| --- | --- |
| `0x00B874` | `0x0800B874` |
| `0x00B900` | `0x0800B900` |
| `0x010A20` | `0x08010A20` |
| `0x010C40` | `0x08010C40` |

These references appear in literal pools near Thumb routines. `fe_extract thumb-window` now resolves the matching `ldr-literal` instructions:

| Instruction | Register | Literal pool address | Loaded value | Classification |
| --- | --- | --- | --- | --- |
| `0x0800B820` | `r5` | `0x0800B874` | `0x08B91588` | ROM table pointer |
| `0x0800B8AC` | `r5` | `0x0800B900` | `0x08B91588` | ROM table pointer |
| `0x080109D6` | `r4` | `0x08010A20` | `0x08B91588` | ROM table pointer |
| `0x08010BFA` | `r4` | `0x08010C40` | `0x08B91588` | ROM table pointer |
| `0x080109E4` | `r1` | `0x08010A24` | `0x06008000` | VRAM |
| `0x08010C08` | `r1` | `0x08010C44` | `0x06001000` | VRAM |
| `0x0800B840` | `r0` | `0x0800B878` | `0x02024460` | EWRAM |
| `0x0800B866` | `r1` | `0x0800B87C` | `0x02022860` | EWRAM |

This directly supports the graphics-loading hypothesis: the routines load the candidate ROM table and nearby RAM/VRAM destinations.

Resolved calls near those loads:

| Caller | Target | Current note |
| --- | --- | --- |
| `0x0800B82E`, `0x0800B8BA` | `0x08001398` | helper near IWRAM/system-state access |
| `0x0800B83C`, `0x0800B8C8`, `0x080109E6`, `0x08010C0A` | `0x08013168` | shared helper using table `0x08B928BC`; exact role unknown |
| `0x0800B84C`, `0x0800B8D8`, `0x080109FE`, `0x08010C20` | `0x080C57B4` | Thumb-to-ARM stub; ARM branch at `0x080C57B8` targets `0x0800043C` |
| `0x0800B85C`, `0x0800B8E8`, `0x08010A18`, `0x08010C38` | `0x08001084` | stages data into `0x02022860 + offset` using `CpuSet`/`CpuFastSet` |

The ARM target `0x0800043C` has a prologue, internal branch loops, and returns via `BX LR`. This looks like a low-level transfer/copy routine, but it is not named yet.

See `docs/routines.md` for routine working names and evidence. Current relevant working names:

| Address | Working name | Summary |
| --- | --- | --- |
| `0x08013168` | `dispatch_decompress_or_copy` | selects BIOS decompression/copy wrapper through table `0x08B928BC` |
| `0x0800043C` | `apply_tsa_with_screen_entry_addend` | applies source halfwords to destination while adding a BG screen-entry addend |
| `0x08001084` | `copy_to_ewram_02022860` | transfer helper using `CpuSet`/`CpuFastSet` and staging buffer `0x02022860` |
| `0x0800179C` | `flush_palette_staging_to_palram` | copies `0x02022860` to `0x05000000` via `CpuFastSet` |
| `0x08001398` | `read_runtime_state_bits` | runtime state helper, exact role still unclear |

Observed sequence near `0xB91588`:

| Entry | Offset | Slot0 | Slot1 | Slot2 |
| ---: | --- | --- | --- | --- |
| 0 | `0xB91588` | `0x080CCD24` LZ77, 20480 bytes | `0x080D07F8` TSA/tilemap candidate | `0x080D0CAC` palette candidate |
| 1 | `0xB91594` | `0x080D0DAC` LZ77, 20480 bytes | `0x080D4820` TSA/tilemap candidate | `0x080D4CD4` palette candidate |
| 2 | `0xB915A0` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8760` palette candidate |
| 3 | `0xB915AC` | `0x080D4DD4` LZ77, 20480 bytes | `0x080D82AC` TSA/tilemap candidate | `0x080D8860` palette candidate |

## Investigated Candidates

These ranges have been probed but are not yet promoted to known gameplay/data tables.

| Offset | Address | Count | Evidence | Current classification |
| --- | --- | ---: | --- | --- |
| `0x008618` | `0x08008618` | 131 | `data/derived/probe_008618.json` | likely Thumb dispatch/code pointer table |
| `0x00A150` | `0x0800A150` | 132 | `data/derived/probe_00A150.json` | likely Thumb dispatch/code pointer table |
| `0x083DAC` | `0x08083DAC` | 130 | `data/derived/probe_083DAC.json` | likely Thumb dispatch/code pointer table |
| `0x088438` | `0x08088438` | 130 | `data/derived/probe_088438.json` | likely code pointer table, mixed first-level entries |
| `0x0498E8` | `0x080498E8` | 10 | `data/derived/probe_0498E8.json` | mixed/code-heavy; LZ77 flag is a false positive from an in-place pointer table |

## Classification Rules

Before promoting a candidate table here:

- Confirm the range on the expected target ROM with `fe_dump check-target`.
- Record both file offset and GBA address.
- Inspect several entries, not only the first one.
- Record the structure size or termination rule if known.
- Record at least one command that reproduces the observation.

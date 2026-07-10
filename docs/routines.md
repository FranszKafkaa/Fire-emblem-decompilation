# Routine Notes

This file tracks code routines that are relevant to Milestone 1 data discovery. Names here are working names unless explicitly marked as confirmed.

## BIOS SWI Wrappers

The region near `0x080BFA00` contains small Thumb wrappers around GBA BIOS SWI calls.

Command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x0BFA00 24
```

Observed wrappers:

| Address | Instruction | BIOS call | Working meaning |
| --- | --- | --- | --- |
| `0x080BFA0C` | `DF0C` | `CpuFastSet` | fast memory copy/fill |
| `0x080BFA10` | `DF0B` | `CpuSet` | memory copy/fill |
| `0x080BFA20` | `DF13` | `HuffUnComp` | Huffman decompression |
| `0x080BFA24` | `DF12` | `LZ77UnCompVram` | LZ77 decompress to VRAM |
| `0x080BFA28` | `DF11` | `LZ77UnCompWram` | LZ77 decompress to WRAM |
| `0x080BFA38` | `DF15` | `RLUnCompVram` | RLE decompress to VRAM |
| `0x080BFA3C` | `DF14` | `RLUnCompWram` | RLE decompress to WRAM |

## `0x08013168`: Decompression Dispatcher Candidate

Working name: `dispatch_decompress_or_copy`.

Evidence:

- Called near routines that load asset table `0x08B91588`.
- Loads literal `0x08B928BC`.
- Masks a mode/type value with `0xF0`, shifts it, indexes into `0x08B928BC`, then branches indirectly through the selected function pointer.
- The table `0x08B928BC` contains Thumb pointers to known BIOS decompression wrappers.

Commands:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x013168 48
./build/fe_dump "Fire Emblem (USA, Australia).gba" ptr 0xB928BC 8
```

Important table entries:

| Offset | Value | Target | Meaning |
| --- | --- | --- | --- |
| `0xB928C4` | `0x080BFA25` | `0x080BFA24` | `LZ77UnCompVram` wrapper |
| `0xB928C8` | `0x080BFA29` | `0x080BFA28` | `LZ77UnCompWram` wrapper |
| `0xB928CC` | `0x080BFA21` | `0x080BFA20` | `HuffUnComp` wrapper |
| `0xB928D0` | `0x080BFA21` | `0x080BFA20` | `HuffUnComp` wrapper |
| `0xB928D4` | `0x080BFA39` | `0x080BFA38` | `RLUnCompVram` wrapper |
| `0xB928D8` | `0x080BFA3D` | `0x080BFA3C` | `RLUnCompWram` wrapper |

Current conclusion:

- `0x08013168` is very likely a generic decompression/copy dispatcher.
- It should not be named as only LZ77-specific, because the table includes Huffman and RLE wrappers too.

## `0x0800043C`: Tilemap/TSA Apply Candidate

Working name: `apply_tsa_with_screen_entry_addend`.

Evidence:

- Reached from Thumb/ARM stub around `0x080C57B4`.
- Reads two bytes from source at entry (`ldrb`, `ldrb`), likely dimensions.
- Iterates over source halfwords (`ldrh`) and writes destination halfwords (`strh`).
- Adds caller-provided `r2` to each source halfword before storing.
- Uses nested branch loops.

Command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" arm-window 0x00043C 24
```

Important instructions:

| Address | Instruction | Meaning |
| --- | --- | --- |
| `0x08000440` | `ldrb` | reads first source byte, likely width/count |
| `0x08000444` | `ldrb` | reads second source byte, likely height/count |
| `0x0800045C` | `ldrh` | reads source tilemap/TSA halfword |
| `0x08000460` | data-processing | adds caller-provided screen-entry addend |
| `0x08000464` | `strh` | writes destination tilemap halfword |
| `0x08000474` | `b` to `0x0800045C` | inner loop |
| `0x08000484` | `b` to `0x08000458` | outer loop |
| `0x0800048C` | `bx` | returns |

Current conclusion:

- This does not look like raw byte copy or LZ77 decompression.
- It looks like applying a compact tilemap/TSA-like structure into a destination tilemap buffer while adding a BG screen-entry addend.
- In the `0x08B91588` graphics asset table flow, this routine consumes `slot1`, not `slot2`.

Observed addends in the graphics table flow:

| Caller | Destination | Source | Addend |
| --- | --- | --- | --- |
| `0x0800B84C`, `0x0800B8D8` | `0x02024460` | `slot1` | `0x8000` |
| `0x080109FE` | `0x02024460` | `slot1` | `0x8000` |
| `0x08010C20` | `0x02023C60` | `slot1` | `0x0080` |

Current interpretation:

- `r2` is best described as a BG screen-entry addend, not a raw destination offset.
- Values such as `0x0080` fit a tile-number base.
- Values such as `0x8000` fit high BG screen-entry attribute bits, for example palette-bank/attribute bits in 4bpp screen entries.

## `0x08001084`: CPU Transfer Helper Candidate

Working name: `copy_to_ewram_02022860`.

Evidence:

- Uses EWRAM address `0x02022860`.
- Calls `0x080BFA10` (`CpuSet`) and `0x080BFA0C` (`CpuFastSet`).
- Called near routines that load asset table `0x08B91588` after tile/palette data has been selected.
- Stores arguments on entry as source, destination offset, and byte count.
- Computes destination as `0x02022860 + aligned(destination_offset)`.
- Uses `CpuSet` for non-32-byte-aligned sizes and `CpuFastSet` for aligned sizes.
- Calls `0x0800105C` afterward, which sets byte `0x0300000D` to `1`; this looks like a dirty/update flag for the staged transfer buffer.

Command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x001084 64
```

Current conclusion:

- This is a low-level transfer helper using BIOS copy calls and an EWRAM staging area.
- In the `0x08B91588` graphics asset table flow, this routine consumes `slot2`.
- `slot2` may be palette data in the fixed-size `0x100` case, but dynamic-size calls mean it should currently be described as palette/attribute-like staged data until the later upload path from `0x02022860` is identified.
- A later path at `0x0800179C` copies `0x02022860` to `0x05000000` with `CpuFastSet`, confirming that at least the first palette-sized region of this staging buffer is uploaded to PALRAM.

Observed argument patterns:

| Caller | Source | Destination offset | Byte count | Note |
| --- | --- | --- | --- | --- |
| `0x0800B85C` | `slot2` | `0x100` | `0x100` | fixed 256-byte copy into `0x02022960` |
| `0x08010A18` | `slot2` | `0x100` | `word[obj+0x44] << 5` | dynamic size into `0x02022960` |
| `0x08010C38` | `slot2` | `0x000` | `word[obj+0x44] << 5` | dynamic size into `0x02022860` |

## `0x0800179C`: Palette Staging Flush Candidate

Working name: `flush_palette_staging_to_palram`.

Evidence:

- Appears in a larger routine that checks runtime state around `0x03002870 + 0x68`.
- Loads source `0x02022860`.
- Builds destination `0x05000000` from `0xA0 << 19`.
- Uses `CpuFastSet`.
- Uses transfer control/value `0x100`.

Command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x001790 48
```

Current conclusion:

- This is a strong candidate for copying the palette staging buffer to GBA palette RAM.
- It explains why `0x08001084` marks `0x0300000D`: that flag likely means the palette staging buffer needs flushing.
- Only the first flush path is mapped here; other consumers of `0x02022860` exist and need separate classification before the whole staging buffer layout is considered complete.

## `0x08001398`: Runtime State / Register Helper Candidate

Working name: `read_runtime_state_bits`.

Evidence:

- Called near routines that load asset table `0x08B91588`.
- Calls nearby helper `0x08001348`.
- Performs shifts/masks and returns a derived value.
- Nearby routines access IWRAM addresses such as `0x03002880`, `0x03002884`, and `0x03002888`.

Command:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" thumb-window 0x001398 64
```

Current conclusion:

- This helper likely reads or derives runtime state/configuration bits.
- It is not yet directly tied to one specific asset-table slot.

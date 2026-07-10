# Known Tables

This file tracks ROM ranges that have been investigated enough to name. Keep uncertain ranges in `docs/annotations.md` until they have evidence.

## Target ROM

- Target: `AE7E01 Rev.0`
- Title: `FIREEMBLEME`
- Size: `16777216` bytes
- FNV-1a 64: `0xF1194373E24C9BF0`

## Table Status

No table has been classified yet.

## Investigated Candidates

These ranges have been probed but are not yet promoted to known gameplay/data tables.

| Offset | Address | Count | Evidence | Current classification |
| --- | --- | ---: | --- | --- |
| `0x008618` | `0x08008618` | 131 | `data/derived/probe_008618.json` | likely Thumb dispatch/code pointer table |
| `0x00A150` | `0x0800A150` | 132 | `data/derived/probe_00A150.json` | likely Thumb dispatch/code pointer table |
| `0x083DAC` | `0x08083DAC` | 130 | `data/derived/probe_083DAC.json` | likely Thumb dispatch/code pointer table |
| `0x088438` | `0x08088438` | 130 | `data/derived/probe_088438.json` | likely code pointer table, mixed first-level entries |

## Classification Rules

Before promoting a candidate table here:

- Confirm the range on the expected target ROM with `fe_dump check-target`.
- Record both file offset and GBA address.
- Inspect several entries, not only the first one.
- Record the structure size or termination rule if known.
- Record at least one command that reproduces the observation.

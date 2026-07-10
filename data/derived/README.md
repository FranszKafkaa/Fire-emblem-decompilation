# Derived Data

This directory is for small, documented data exports produced from the user's local ROM.

## Versioned

Commit only promoted data that is:

- small
- documented in `data/known_tables.md`
- useful as a stable engine fixture
- not a direct copyrighted asset dump

Current promoted files:

- `engine_trig_sine_quarter_u12.json`
- `engine_trig_cosine_quarter_u12.json`
- `known_metadata.json`

`known_metadata.json` is a small manifest of documented table/range metadata. It does not contain raw ROM bytes or decompressed asset payloads.

Regenerate promoted files with:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" known-tables data/derived
```

Verify promoted files with:

```sh
./build/fe_extract "Fire Emblem (USA, Australia).gba" verify-known-tables data/derived
```

## Ignored

Do not commit scratch analysis output. These files are reproducible and may change often:

- `pointer_runs_*.json`
- `ranked_pointer_runs_*.json`
- `probe_*.json`

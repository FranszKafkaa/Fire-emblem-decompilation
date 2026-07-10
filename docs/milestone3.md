# Milestone 3: Native Presentation

Milestone 3 moves stable workflows behind the SDL application. The CLI remains available for reverse-engineering, but user-facing decompilation should happen through the native window.

Status: in progress.

## Current SDL Workflow

The SDL app now performs the first stable frontend workflow:

1. The user launches `fe_native`.
2. The user clicks `OPEN ROM`, drags a local `.gba` ROM into the window, presses `O`, or passes the ROM path as the first argument.
3. The app validates the target ROM identity as `AE7E01 Rev.0`.
4. If the ROM matches, the app loads `data/derived/known_metadata.json`.
5. The app loads the promoted quarter-wave trig fixtures:
   - `engine_trig_sine_quarter_u12.json`
   - `engine_trig_cosine_quarter_u12.json`
6. The app compares fixture target IDs and FNV-1a hashes against the selected ROM.
7. The user can click `VERIFY` or press `V` to compare promoted `u16_le` fixture values against the ROM bytes.
8. The user can click `REPORT` or press `R` to generate a safe native report summary.
9. The app updates the window title, text labels, detail fields, and visual status bars.

This replaces the previous SDL-side pointer-run scan. Pointer scans remain CLI analysis helpers.

The workflow itself lives outside SDL:

- `fe::app::RomWorkflowResult`
- `fe::app::WorkflowIssue`
- `fe::app::derived_dir_from_executable`
- `fe::app::load_rom_workflow`

`main.cpp` consumes that result and handles only window state, drawing, drag-and-drop, and events.

The dashboard drawing is also split out of `main.cpp`:

- `fe::app::UiState`
- `fe::app::draw_dashboard`
- `fe::app::contains_point`
- internal helpers for buttons, panels, status cards, and bitmap text

`main.cpp` now owns lifecycle and event dispatch; `app_ui.cpp` owns the current SDL dashboard composition.

## Visual Status

The app currently renders an SDL2 dashboard with a built-in bitmap text renderer:

- ROM status
- metadata status
- engine fixture status
- selected ROM filename
- target ID
- ROM size
- FNV-1a hash
- known table count
- loaded fixture count
- current status or error message
- visible `OPEN ROM` control
- visible `VERIFY` control
- visible `REPORT` control

The current composition uses a top action bar, a ROM input panel, a promoted-data panel, and three status cards. The text renderer is intentionally dependency-free SDL drawing for now. A later UI pass can replace it with SDL_ttf or another text stack if richer typography becomes necessary.

## File Selection

The app supports three ROM selection paths:

- visible `OPEN ROM` button
- `O` keyboard shortcut
- SDL drag-and-drop

On macOS, the button and shortcut use the native file picker through `/usr/bin/osascript`. On platforms without that backend, drag-and-drop and command-line ROM paths remain supported until a platform-specific picker is added.

## Verification

The app now has a native promoted-data verification path:

- visible `VERIFY` button
- `V` keyboard shortcut
- no `fe_extract` subprocess
- compares promoted `u16_le` fixture values directly against the selected ROM
- reports checked table count, checked value count, and mismatch count

This is the SDL-facing equivalent of the stable part of `verify-known-tables` for the currently promoted engine tables.

## Safe Report

The app now has a native safe-report summary path:

- visible `REPORT` button
- `R` keyboard shortcut
- no `fe_extract` subprocess
- validates promoted data through the native workflow
- scans 100% of the ROM for pointer runs with the stable `min_run=8` rule
- reports pointer-run count and scan coverage in the UI

This is the SDL-facing summary form of the stable `milestone1-report` path. Detailed low-level ranked output remains CLI-only.

## Error States

The app workflow now classifies user-facing failures:

- `WRONG ROM`
- `MISSING DATA`
- `METADATA MISMATCH`
- `FIXTURE MISMATCH`
- `VERIFY MISMATCH`
- `REPORT MISMATCH`
- `READ ERROR`

The dashboard displays these labels in the ROM panel and affected status cards instead of only showing a generic failure message.

## Tests

Run:

```sh
cmake --build build
./build/fe_app_tests
ctest --test-dir build --output-on-failure
```

The app workflow tests cover:

- target ROM identity
- FNV-1a match
- promoted metadata loading
- promoted trig fixture loading
- promoted fixture value verification against ROM bytes
- safe report summary
- full-ROM pointer-run coverage
- missing promoted-data classification
- known table count
- candidate range count
- fixture count

## Boundary

Milestone 3 should not move low-level scratch tools into the app. These remain CLI-only until they become stable user workflows:

- raw hex dump
- ad hoc pointer scans
- table probes
- Thumb/ARM windows
- temporary JSON generation

Stable workflows that are suitable for SDL:

- ROM validation
- promoted metadata loading
- promoted fixture verification
- safe report/status summaries
- later, explicit regeneration of promoted derived data

## Next

1. Add non-macOS file picker backends if needed.
2. Expand native verification as more promoted table types are added.
3. Add map/sprite/text-window rendering once enough native data exists.

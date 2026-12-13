# Integrated engine build — verified 2026-12-13

`mena-engine.exe` was built from the full engine source with patches
`0001-remove-f9-f10.patch` and `0002-compiling-overlay-mena.patch` applied
(F9/F10 removed; Compiling pipelines overlay in the GTA VI MENA F4 panel
design: dark navy, mint green, no orange bar).

- Target: `x86_64-pc-windows-gnu`, release profile, PE32+ x64
- Package: GTA VI MENA V1.0.5 integrated (launcher + `engine/mena-engine.exe`
  + `engine/shader-replace/` + MinGW runtime DLLs)
- Save data is untouched: the launcher keeps using the existing data
  directory (`LARP_DATA_DIR`); only the shader cache is fresh beside the
  launcher (`LARP_CACHE_DIR`).
- Note for CI: the engine binary produced by Cargo is named `vodka.exe`
  (package `larp`, `[[bin]] name = "vodka"`); rename it to
  `engine/mena-engine.exe` when packaging, and ship `shader-replace/`
  beside it.

## V1.0.7 — missing MinGW runtime DLL fixed (2026-12-13)

The GNU-built `mena-engine.exe` imports `libstdc++-6.dll`, which in turn
imports `libgcc_s_seh-1.dll` and `libwinpthread-1.dll`. V1.0.5/V1.0.6
shipped only the first and third, so Windows refused to start the engine
("libgcc_s_seh-1.dll was not found"). V1.0.7 bundles all three MinGW
runtime DLLs (GCC 13 posix variant, matching the shipped libstdc++) in
`engine/` beside `mena-engine.exe`. Import closure verified with
`objdump -p` on the launcher, engine, and all three DLLs: every
non-system DLL is bundled. Launcher bumped to V1.0.7.

## V1.0.8 — update progress + compiling overlay redesign (2026-12-13)

- Launcher: update download/install now shows a progress bar with
  percentage and MB in the interface (floating card on every page,
  Updates section in Settings, percentage on the top UPDATE pill).
  Download streams to disk (0-85%), then verify (88%), install (92-97%),
  restart (100%). The apply script copies the whole package (launcher +
  engine), preserving cache, data/save and settings.
- Launcher UI elements slightly smaller overall (UI scale 0.95 -> 0.88).
- Engine: Compiling pipelines overlay redesigned — clean modern card at
  the bottom of the screen (not top center), F4 panel-like text
  (GTA VI MENA / ADVANCED, big green percent, count, thin mint bar),
  rounded corners. Patch `0002-compiling-overlay-mena.patch` updated and
  verified to apply cleanly; engine rebuilt for Windows x64.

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

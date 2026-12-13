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

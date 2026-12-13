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

## V1.0.9 — "not responding" during compiling fixed (2026-12-13)

Root cause from the log: the integrated build uses a fresh shader cache
beside the launcher, so first launch recompiles ~83k pipelines
(`listed=0 queued=0`, stall at frame 29, submitting thread busy 60s+).
The old build reused the populated cache, so it never showed this.
Windows ghosted the window ("mena-engine.exe is not responding") even
though compilation was progressing.

- Engine: `DisableProcessWindowsGhosting()` at startup
  (patch `0003-no-not-responding-ghosting.patch`) — no more dialog.
- Launcher: seeds the integrated cache by copying the previous
  install's cache (`%APPDATA%\app.skuza.vodka\cache`) when ours is
  empty, so most users skip the long compile entirely. Copy only;
  old cache and save data untouched.
- Engine overlay: Compiling pipelines text overlap fixed — big percent
  on its own row, label + count on the row below (was
  "COMPILING PIPELINE684 / 83495").
- Launcher updates are announcement-only now: no in-app download or
  install. A "New update available" card/pill opens the GitHub
  release page; the user downloads it himself.

## V1.0.10 — compiling overlay tweaks (2026-12-13)

- Engine overlay: removed the green accent stripe across the top of the
  Compiling pipelines card (rounded corner panels only; plain menu keeps
  its stripe), and the compiling banner is drawn at 85% scale — slightly
  smaller. F4 panel / F5 speedometer unchanged.
- Patch `0002-compiling-overlay-mena.patch` regenerated from the full
  overlay diff (includes the V1.0.9 text-overlap fix) and verified to
  apply cleanly to the pristine source.
- Launcher bumped to V1.0.10. Built locally, delivered as zip first;
  GitHub push held until everything is finished.

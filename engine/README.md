# Engine (integrated) / المحرك المدمج

Phase 2 of `docs/INTEGRATION_PLAN.md`.

- Upstream: https://github.com/skuza-oss/vodka
- Pinned commit: `ad61e45734ef790fe2de3f16e425eb566e48fc2d` (v0.7.0)
- License: GPL-3.0-or-later — this project stays open source; the
  corresponding source is upstream at the pinned commit plus
  `patches/` in this folder.
- `patches/0001-remove-f9-f10.patch` — removes the engine F9 perf
  overlay and F10 settings menu (GTA VI MENA F4/F5/Tune replace
  them). Keys are still swallowed so the game never sees them.
- Build on Windows: `.\build-engine.ps1` → `dist\mena-engine.exe`.

- `patches/0002-compiling-overlay-mena.patch` — "Compiling pipelines"
  overlay redesigned to the F4 panel design/colors (dark navy card,
  GTA VI MENA / ADVANCED header, big green percent, mint bar). No
  orange bar.
- CI: `.github/workflows/build-engine.yml` builds `mena-engine.exe`
  + launcher on `windows-latest` and uploads the integrated ZIP.
- Launcher: PLAY prefers `engine\mena-engine.exe` beside itself and
  falls back to the external runtime. Save data dir is never changed;
  integrated mode uses a fresh `cache\` beside the launcher.
- `patches/0003-no-not-responding-ghosting.patch` — disables Windows
  "not responding" ghosting during first-run shader compilation.
- Updates are announcement-only: the launcher checks GitHub Releases
  and links to the release page; it does not download/install itself.

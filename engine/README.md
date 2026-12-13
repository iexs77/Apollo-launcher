# Engine (integrated) / المحرك المدمج

Phase 1 of `docs/INTEGRATION_PLAN.md`.

- Upstream: https://github.com/skuza-oss/vodka
- Pinned commit: `ad61e45734ef790fe2de3f16e425eb566e48fc2d` (v0.7.0)
- License: GPL-3.0-or-later — this project stays open source; the
  corresponding source is upstream at the pinned commit plus
  `patches/` in this folder.
- `patches/0001-remove-f9-f10.patch` — removes the engine F9 perf
  overlay and F10 settings menu (GTA VI MENA F4/F5/Tune replace
  them). Keys are still swallowed so the game never sees them.
- Build on Windows: `.\build-engine.ps1` → `dist\mena-engine.exe`.

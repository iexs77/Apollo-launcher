# Integration Plan — GTA VI MENA integrated build
# خطة الدمج — نسخة GTA VI MENA المدمجة

## Goal / الهدف
EN: One GTA VI MENA package that runs the game by itself — no external
Vodka install. Our launcher stays the only UI; the Vodka engine (Rust,
`apps/larp`) ships inside our package as `engine\mena-engine.exe`,
launched directly by PLAY. F9 (engine perf overlay) and F10 (engine
settings menu) are removed — our F4 panel, F5 speedometer and Tune
settings replace them.

AR: حزمة وحدة GTA VI MENA كتشغل اللعبة بوحدها، بلا Vodka خارجي.
اللانشر ديالنا هو الواجهة الوحيدة، ومحرك Vodka كيكون داخل الحزمة
باسم `engine\mena-engine.exe` وكيتشغل مباشرة بـ PLAY. حيّدنا F9 وF10
حيت عندنا F4 وF5 وإعدادات Tune.

## What we inspected / شنو فحصنا
- Upstream: `skuza-oss/vodka`, pinned commit
  `ad61e45734ef790fe2de3f16e425eb566e48fc2d` (v0.7.0).
- License: **GPL-3.0-or-later** (`LICENSE`, workspace `Cargo.toml`).
  Consequence: the integrated build must stay open source, ship the
  license + corresponding source, and credit upstream. Our repo is
  already public — keep it that way; add `LICENSE` + `NOTICE` in phase 2.
- Architecture: Rust workspace (edition 2024, rust 1.98.1,
  `x86_64-pc-windows-msvc`). Crates: `larp-core/pe/loader/hle/gpu/
  shader/formats/pipeline/game/ultrawide/deflate/opus/tracy`.
  Binary: `apps/larp` (clap CLI: `run <exe> --execute --console
  series-s`). Their Tauri launcher (`launcher/`) is NOT used.
- Paths via env: `LARP_GAME_DIR`, `LARP_DATA_DIR` (saves/settings,
  never in cache), `LARP_CACHE_DIR` (shaders/pipelines) —
  `crates/larp-core/src/config.rs`. Our launcher already sets these.
- Settings: engine reads `settings.ini` + `bindings.ini` in data dir
  (`crates/larp-game/src/settings.rs`); launcher Tune must write the
  same keys (phase 3 mapping table).
- F9: `crates/larp-hle/src/modules/gameinput.rs::perf_key` →
  `larp_gpu::overlay::perf::toggle()`. F10: same file `menu_input`
  `(0x79, menu::TOGGLE)` → `crates/larp-hle/src/settings/menu.rs`.
- Mods: native mods + VISE are separate (upstream README). Arabic
  `winmm.dll`, VISE `xinput1_4.dll`/`scripts`, Kerosene load beside
  the engine exe — so they must move beside `mena-engine.exe`.

## User decisions / قرارات المستخدم
- Preserve **save only**. Shader cache and VISE may be rebuilt/redone.
- Remove F9 and F10.
- No build names in the visible UI.

## Phases / المراحل
1. **Phase 1 (started):** `engine/` folder in this repo: pinned
   upstream, `patches/0001-remove-f9-f10.patch` (verified `git apply
   --check` against v0.7.0), `build-engine.ps1` (clone pinned commit,
   apply patches, `cargo build --release -p larp`, rename to
   `mena-engine.exe`). Launcher unchanged.
2. **Phase 2:** Launcher PLAY targets `engine\mena-engine.exe` beside
   itself; first-run migration: copy save from old data dir only
   (`7952987A` etc.), fresh cache dir, re-detect game folder; keep old
   Vodka untouched as fallback. Add GPL `LICENSE`/`NOTICE`, source
   offer in README EN/AR.
3. **Phase 3:** Tune → `settings.ini` mapping (picture, upscaling/FG,
   RT, quality, panel, controls, language, sound); remove dead F9/F10
   settings rows; bindings preserved.
4. **Phase 4:** Mods beside engine: Arabic `winmm.dll` + dict/font,
   VISE (`xinput1_4.dll`, `vise_core.dll`, `scripts/mena_speed.luau`),
   Kerosene check; toggles in Mods page move files in/out with backup.
5. **Phase 5:** Package + updater: single ZIP (launcher + engine +
   scripts), GitHub Release, in-app update; size budget ~30–60 MB.
6. **Phase 6:** Hardening: crash log, shader warm-up progress,
   fallback to external Vodka if engine fails.

## Risks / المخاطر
- Build needs Windows + MSVC + DXC (`scripts/build-release.ps1`);
  Linux VM cannot produce the final engine exe — build on user PC or
  GitHub Actions `windows-latest` (preferred, reproducible).
- GPL: distributing the engine without source/license = violation.
  Mitigation: public repo, pinned upstream + patches = corresponding
  source.
- Save format tied to data dir layout: copy, never move; verify load
  before deleting anything. Backups `7952987A-before*` stay.
- Arabic/VISE/Kerosene DLL conflicts beside new exe name: test one by
  one (Arabic first, then VISE speed, then Kerosene).
- Upstream updates: rebase patches per release; keep patch set small.
- Antivirus false positives on unsigned exe: publish SHA-256.

## Testing / الاختبار
- Patch applies cleanly on pinned commit (done, phase 1).
- Engine boots game Series S borderless 1080p, save loads, FPS ≈
  current Vodka baseline (~27 real), F9/F10 do nothing, F4/F5 work,
  Arabic menus, speedometer real MPH, timer/RUNNING, updater sees
  next release. Rollback: old Vodka folder untouched.

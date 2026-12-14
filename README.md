# GTA VI MENA V1.0.19

A modern, lightweight launcher for **GTA VI MENA** with a dark navy interface, mint-green accents, a real in-game performance panel, and a real speedometer.

<p align="center">
  <img alt="Windows 10 · 11 native" src="https://img.shields.io/badge/Windows_10_%C2%B7_11-native-2563eb?style=flat-square">
  <img alt="Direct3D 12" src="https://img.shields.io/badge/Direct3D_12-host-16a34a?style=flat-square">
  <img alt="NVIDIA RTX DLSS" src="https://img.shields.io/badge/NVIDIA_RTX-DLSS_%2B_Frame_Generation-76b900?style=flat-square">
  <img alt="AMD FSR" src="https://img.shields.io/badge/AMD_FSR-upscaling_%2B_FG-ed1c24?style=flat-square">
  <img alt="Intel XeSS" src="https://img.shields.io/badge/Intel_XeSS-upscaling_%2B_FG-0071c5?style=flat-square">
</p>

<p align="center">
  <img alt="License GPL-3.0-or-later" src="https://img.shields.io/badge/license-GPL--3.0--or--later-dc2626?style=flat-square">
  <a href="https://github.com/iexs77/GTA-VI-MENA/releases"><img alt="Download latest release" src="https://img.shields.io/badge/download-latest_release-16a34a?style=flat-square"></a>
  <img alt="Light updates changed files only" src="https://img.shields.io/badge/updates-light_%C2%B7_changed_files_only-0ea5e9?style=flat-square">
</p>

<p align="center"><strong>WORKS TODAY</strong></p>

<p align="center">
  <img alt="Default DLSS Performance FG 3x 60 FPS cap" src="https://img.shields.io/badge/default-DLSS_Performance_%C2%B7_FG_3x_%C2%B7_60_FPS_cap-16a34a?style=flat-square">
  <img alt="Frame generation 2x 3x 4x" src="https://img.shields.io/badge/frame_generation-2x_%C2%B7_3x_%C2%B7_4x-7c3aed?style=flat-square">
  <img alt="Real FG status" src="https://img.shields.io/badge/FG_status-real_%E2%80%94_FG_3x_ON-059669?style=flat-square">
</p>

<p align="center">
  <img alt="RUNTIMES official sources SHA-256 verified" src="https://img.shields.io/badge/RUNTIMES-official_sources_%C2%B7_SHA--256_verified-2563eb?style=flat-square">
  <img alt="D3D12 Agility SDL3 Streamline" src="https://img.shields.io/badge/runtimes-D3D12_Agility_%C2%B7_SDL3_%C2%B7_Streamline-475569?style=flat-square">
  <img alt="Ray Reconstruction" src="https://img.shields.io/badge/NVIDIA-Ray_Reconstruction-76b900?style=flat-square">
</p>

<p align="center">
  <img alt="F4 performance panel" src="https://img.shields.io/badge/in--game_overlay-F4_performance_panel-f97316?style=flat-square">
  <img alt="F5 speedometer" src="https://img.shields.io/badge/in--game_overlay-F5_speedometer_%C2%B7_real_speed-0ea5e9?style=flat-square">
  <img alt="Save and shader cache preserved" src="https://img.shields.io/badge/save_%2B_shader_cache-preserved-16a34a?style=flat-square">
  <img alt="Direct launch no console" src="https://img.shields.io/badge/PLAY-direct_launch_%C2%B7_no_console-334155?style=flat-square">
</p>

## Highlights

- **Direct launch** — PLAY starts the game directly, no console window.
- **F4 performance panel** — real FPS, frame time, live graph, CPU / GPU / RAM / VRAM. Transparent, draggable, resizable, closes with the game.
- **F5 speedometer** — MPH, 0–60 timing and G-force from real in-game vehicle speed (VISE).
- **RUNTIMES** — download D3D12 Agility, SDL3, DLSS, Ray Reconstruction, Streamline, FSR and XeSS from official sources, SHA-256 verified, with **Download all missing**.
- **Upscaling & frame generation** — DLSS / FSR / XeSS, upscaler mode, FG multiplier and FPS cap. Default: DLSS Performance + FG 3x + 60 FPS cap.
- **Real FG status** — F4 shows `FG 3x ON` only when frame generation is really running.
- **Complete settings** — Picture, ray tracing, game quality, panel, controls, language and sound, with presets.
- **Light updates** — announcement-only; **View update** opens the GitHub Release. Only changed files ship.
- **Your data is preserved** — existing save folder and shader cache are reused, never overwritten.

## Install

1. Build the launcher (see [BUILDING.md](BUILDING.md)) or use a ready release.
2. Ship the integrated engine in `engine/` beside the launcher (see `engine/README.md`), with VISE and `engine/scripts/mena_speed.luau` for the speedometer.
3. Open **RUNTIMES** and press **Download all missing**.
4. Run the launcher and press **PLAY**.
5. In game (Borderless), press **F4** for the performance panel and **F5** for the speedometer.

> On foot, the speedometer shows `--` because there is no vehicle speed. No fake numbers are shown.

## Project structure

```text
src/main.cpp            Launcher source (Win32 + GDI+)
src/app.rc              Resource file (icon)
scripts/mena_speed.luau VISE script that reads real vehicle speed
docs/                   Preview and feature cards
tools/make_icon.py      Regenerates src/icon.ico (dark navy / mint)
```

## Build

See [BUILDING.md](BUILDING.md).

## Architecture

How GTA VI MENA is put together, from the launcher down to the Windows PC GPU:

```mermaid
flowchart TD
    A["GTA-VI-MENA.exe<br/>Desktop Launcher<br/>PLAY · Tune · RUNTIMES · Updates"]
    B["Compatible x86-64 Title Code<br/>Existing game files, kept clean<br/>Save folder preserved"]
    C["engine/mena-engine.exe<br/>Integrated Engine Loader<br/>Map · Bind · TLS · Hooks · Crash handling"]
    D["Compatibility Layer<br/>Console OS · Memory · Files · DirectStorage<br/>Input / SDL3 · Audio"]
    E["GPU Translation<br/>D3D12.X to Host Direct3D 12"]
    F["Title Memory Events<br/>Heap feed · Texture events · Pager<br/>Page tables"]
    G["Pipelines<br/>Shader cache beside the launcher<br/>Compiling Pipelines overlay"]
    H["Ray Tracing + Upscaling<br/>DLSS / FSR / XeSS · Streamline<br/>Frame Generation · FPS cap"]
    I["Shader Translation<br/>Console shaders to Host DXIL<br/>Replacement shaders"]
    J["RUNTIMES<br/>D3D12 Agility · SDL3 · DLSS · Streamline<br/>FSR · XeSS — official sources, SHA-256 verified"]
    K["In-Game Overlays<br/>F4 Performance Panel + real FG status<br/>F5 Speedometer via VISE<br/>engine/scripts/mena_speed.luau"]
    L["Host Direct3D 12 Device"]
    M["Windows PC GPU"]

    A --> B --> C --> D --> E
    E --> F
    E --> G
    E --> H
    E --> I
    F --> L
    G --> L
    H --> L
    I --> L
    A -. "Download all missing" .-> J
    J -. "installed into engine/" .-> H
    A -.-> K
    K -.-> L
    L --> M
```

- **Launcher** (`GTA-VI-MENA.exe`) — PLAY, Tune settings, the RUNTIMES page, announcement-only updates, and the F4/F5 overlays. It launches the integrated engine directly, with no console window.
- **Integrated engine** (`engine/mena-engine.exe`) — loads the compatible x86-64 title code and runs the compatibility and GPU-translation layers, so no external build is needed.
- **Runtimes** — D3D12 Agility, SDL3, DLSS, Ray Reconstruction, Streamline, FSR and XeSS are downloaded from official sources inside the launcher and verified with SHA-256 before being installed into `engine/`.
- **Pipelines and cache** — the shader cache lives in `cache/` beside the launcher and is preserved across updates, with the Compiling Pipelines overlay shown in game.
- **Overlays** — F4 shows real FPS, frame time, CPU / GPU / RAM / VRAM and the real Frame Generation status; F5 shows real vehicle speed read inside the game through VISE (`engine/scripts/mena_speed.luau`).
- **Your data** — the existing save folder and shader cache are reused and never overwritten by light updates.

## Updates

Updates are announcement-only. When a newer GitHub Release exists, the launcher shows a new-version card and **View update** opens the Release page. Light updates contain only changed files, so the whole app is not re-downloaded. Saves and shader cache are never touched.

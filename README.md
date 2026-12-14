# GTA VI MENA V1.0.19

A modern, lightweight launcher for **GTA VI MENA** with a dark navy interface, mint-green accents, a real in-game performance panel, and a real speedometer.

## Highlights

| | | |
|---|---|---|
| ![F4](docs/card-1.svg) | ![F5](docs/card-2.svg) | ![PLAY](docs/card-3.svg) |
| ![UI](docs/card-4.svg) | ![Settings](docs/card-5.svg) | ![RUNTIMES](docs/card-3.svg) |

## Features

- **Direct launch** — PLAY starts the game directly, with no console window.
- **F4 performance panel** — real FPS, frame time, live graph, and real CPU / GPU / RAM / VRAM percentages. Transparent, draggable, resizable, and closes with the game.
- **F5 speedometer** — MPH gauge, 0–60 timing, and G-force, using real vehicle speed read inside the game through VISE.
- **Complete settings** — Picture, Upscaling & frame generation, Ray tracing, Game quality, Performance panel, Controls & keys, Language, Sound, and About, with Advanced options and Quality / Performance presets.
- **RUNTIMES page** — download and install D3D12 Agility, SDL3, DLSS, Ray Reconstruction, Streamline, FSR and XeSS from official sources inside the launcher, with SHA-256 verification and a **Download all missing** button.
- **Upscaler / Frame generation / FPS cap controls** — DLSS / FSR / XeSS, upscaler mode, frame-generation multiplier and FPS cap. Defaults: DLSS Performance + Frame Generation 3x + 60 FPS cap.
- **Real Frame Generation status** — the F4 panel shows `FG 3x ON` only when frame generation is really running.
- **Check for updates** — announcement-only: a new-version card opens the GitHub Release page; light updates ship only changed files.
- **Tune animation** — settings sheet slides and fades in smoothly.
- **Light and fast UI** — smooth clicks, dragging, scrolling, and animations.
- **Existing data preserved** — reuses your existing save folder and shader cache, with no rebuild.
- **Dark title bar** — the window title bar matches the dark navy interface.
- **App icon** — dark navy with mint `VI`, matching the launcher palette (regenerate with `tools/make_icon.py`).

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

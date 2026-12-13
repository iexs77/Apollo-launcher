# GTA VI MENA V1.0.10

A modern, lightweight launcher for **GTA VI MENA** with a dark navy interface, mint-green accents, a real in-game performance panel, and a real speedometer.

## Highlights

| | | |
|---|---|---|
| ![F4](docs/card-1.svg) | ![F5](docs/card-2.svg) | ![PLAY](docs/card-3.svg) |
| ![UI](docs/card-4.svg) | ![Settings](docs/card-5.svg) | ![Arabic](docs/card-6.svg) |

## Features

- **Direct launch** — PLAY starts the game directly, with no console window.
- **F4 performance panel** — real FPS, frame time, live graph, and real CPU / GPU / RAM / VRAM percentages. Transparent, draggable, resizable, and closes with the game.
- **F5 speedometer** — MPH gauge, 0–60 timing, and G-force, using real vehicle speed read inside the game through VISE.
- **Complete settings** — Picture, Upscaling & frame generation, Ray tracing, Game quality, Performance panel, Controls & keys, Language, Sound, and About, with Advanced options and Quality / Performance presets.
- **Check for updates** — manual update check in Settings with status, plus in-app install.
- **Tune animation** — settings sheet slides and fades in smoothly.
- **Light and fast UI** — smooth clicks, dragging, scrolling, and animations.
- **Existing data preserved** — reuses your existing save folder and shader cache, with no rebuild.
- **Dark title bar** — the window title bar matches the dark navy interface.
- **App icon** — dark navy with mint `VI`, matching the launcher palette (regenerate with `tools/make_icon.py`).

## Install

1. Build the launcher (see [BUILDING.md](BUILDING.md)) or use a ready release.
2. Install the official **VISE** beside `vodka.exe`.
3. Copy `scripts/mena_speed.luau` into the `scripts` folder beside `vodka.exe`.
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

---

# GTA VI MENA — بالعربية

لانشر عصري وخفيف لـ **GTA VI MENA** بواجهة navy غامقة، أخضر نعناعي، بانيل أداء حقيقي داخل اللعبة، وعداد سرعة حقيقي.

## المميزات

- **تشغيل مباشر** — زر PLAY كيشغّل اللعبة مباشرة بلا نافذة CMD.
- **بانيل F4** — FPS الحقيقي، Frame Time، غراف حي، ونسب CPU / GPU / RAM / VRAM الحقيقية. شفاف، كيتجر بالفأرة، وكيتكبر ويتصغر، وكيتسد مع اللعبة.
- **عداد F5** — سرعة MPH، توقيت 0-60، وقوة G، بالسرعة الحقيقية من داخل اللعبة عبر VISE.
- **إعدادات كاملة** — Picture، Upscaling & frame generation، Ray tracing، Game quality، Performance panel، Controls & keys، Language، Sound، About، مع Advanced وبريسيتات Quality / Performance.
- **واجهة خفيفة** — سلسة فالضغط وجر النافذة والسكرول والأنيميشن.
- **الحفظ محفوظ** — كيستعمل نفس مجلدات الحفظ وshader cache بلا إعادة بناء.
- **شريط عنوان غامق** — متناسق مع الواجهة.
- **أيقونة التطبيق** — navy غامقة مع `VI` بالنعناعي، متناسقة مع ألوان اللانشر.

## التركيب

1. بني اللانشر (شوف [BUILDING.md](BUILDING.md)) ولا استعمل نسخة جاهزة.
2. ركّب **VISE** الرسمي حدا `vodka.exe`.
3. انسخ `scripts/mena_speed.luau` لمجلد `scripts` حدا `vodka.exe`.
4. شغّل اللانشر وضغط **PLAY**.
5. داخل اللعبة (Borderless) ضغط **F4** للبانيل و**F5** لعداد السرعة.

> على رجليك العداد كيبين `--` حيت ما كايناش سرعة مركبة. ما كاينين حتى أرقام مزورة.

## In-app updates / التحديثات داخل التطبيق

EN: The launcher checks GitHub Releases on start. If a newer version is published, an **UPDATE** button appears at the top. Clicking it downloads the release ZIP, verifies its SHA-256 when GitHub provides a digest, shows a download progress bar with percentage in the interface, backs up the current exe, installs the new version and restarts. If no release exists yet, nothing is shown.

AR: اللانشر كيشوف GitHub Releases ملي كيتحل. إلا كانت نسخة جديدة، كيبان زر **UPDATE** الفوق. ملي كتضغط عليه كيحمل ZIP، كيتحقق من SHA-256 إلا كان متوفر، كيبين شريط تحميل بالنسبة المئوية فالواجهة، كيدير نسخة احتياطية من الـexe الحالي، كيثبت النسخة الجديدة وكيعاود يتشغل. إلا ما كانت حتى Release، ما كيبان والو.

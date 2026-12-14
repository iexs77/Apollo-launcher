# GTA VI MENA V1.0.19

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

---

# GTA VI MENA — بالعربية

لانشر عصري وخفيف لـ **GTA VI MENA** بواجهة navy غامقة، أخضر نعناعي، بانيل أداء حقيقي داخل اللعبة، وعداد سرعة حقيقي.

## المميزات

- **تشغيل مباشر** — زر PLAY كيشغّل اللعبة مباشرة بلا نافذة CMD.
- **بانيل F4** — FPS الحقيقي، Frame Time، غراف حي، ونسب CPU / GPU / RAM / VRAM الحقيقية. شفاف، كيتجر بالفأرة، وكيتكبر ويتصغر، وكيتسد مع اللعبة.
- **عداد F5** — سرعة MPH، توقيت 0-60، وقوة G، بالسرعة الحقيقية من داخل اللعبة عبر VISE.
- **صفحة RUNTIMES** — تحميل وتثبيت D3D12 وSDL3 وDLSS وStreamline وFSR وXeSS من المصادر الرسمية داخل اللانشر مع التحقق بـ SHA-256 وزر **Download all missing**.
- **تحكمات Upscaler وFrame Generation وFPS cap** — الافتراضي DLSS Performance + FG 3x + سقف 60 FPS، وحالة FG الحقيقية كتبان فبانيل F4.
- **إعدادات كاملة** — Picture، Upscaling & frame generation، Ray tracing، Game quality، Performance panel، Controls & keys، Language، Sound، About، مع Advanced وبريسيتات Quality / Performance.
- **واجهة خفيفة** — سلسة فالضغط وجر النافذة والسكرول والأنيميشن.
- **الحفظ محفوظ** — كيستعمل نفس مجلدات الحفظ وshader cache بلا إعادة بناء.
- **شريط عنوان غامق** — متناسق مع الواجهة.
- **أيقونة التطبيق** — navy غامقة مع `VI` بالنعناعي، متناسقة مع ألوان اللانشر.

## التركيب

1. بني اللانشر (شوف [BUILDING.md](BUILDING.md)) ولا استعمل نسخة جاهزة.
2. المحرك المدمج كيكون فـ `engine/` حدا اللانشر مع VISE و`engine/scripts/mena_speed.luau`.
3. افتح **RUNTIMES** واضغط **Download all missing**.
4. شغّل اللانشر وضغط **PLAY**.
5. داخل اللعبة (Borderless) ضغط **F4** للبانيل و**F5** لعداد السرعة.

> على رجليك العداد كيبين `--` حيت ما كايناش سرعة مركبة. ما كاينين حتى أرقام مزورة.

## Updates / التحديثات

EN: Updates are announcement-only. When a newer GitHub Release exists, the launcher shows a new-version card and **View update** opens the Release page. Light updates contain only changed files, so the whole app is not re-downloaded. Saves and shader cache are never touched.

AR: التحديثات إعلان فقط. ملي كتكون Release جديدة، اللانشر كيبين بطاقة النسخة الجديدة و**View update** كيفتح صفحة Release. التحديثات خفيفة فيها غير الملفات اللي تبدلات، والحفظ والكاش ما كيتمسوش.

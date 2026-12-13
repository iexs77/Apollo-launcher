# GTA VI MENA

Launcher خاص بـ GTA VI MENA، بتصميم عصري وألوان غامقة: navy قريب للأسود، أخضر نعناعي، ونصوص هادئة.

## المميزات

- زر **PLAY** كيشغّل اللعبة مباشرة بلا نافذة CMD.
- بانيل أداء داخل اللعبة بـ **F4**: FPS الحقيقي، Frame Time، غراف حي، ونسب CPU/GPU/RAM/VRAM الحقيقية. البانيل شفاف، كيتجر بالفأرة، وكيتكبر ويتصغر.
- عداد سرعة بـ **F5**: MPH، توقيت 0-60، وقوة G، بالسرعة الحقيقية من داخل اللعبة عبر VISE.
- إعدادات كاملة: Picture، Upscaling & frame generation، Ray tracing، Game quality، Performance panel، Controls & keys، Language، Sound، About، مع Advanced وبريسيتات Quality/Performance.
- الواجهة خفيفة وسلسة فالضغط وجر النافذة.
- كيستعمل نفس مجلدات الحفظ وshader cache الموجودة، بلا إعادة بناء.

## البنية

- `src/main.cpp` — سورس اللانشر كامل (Win32 + GDI+).
- `src/app.rc` — ملف الموارد (الأيقونة).
- `scripts/mena_speed.luau` — سكريبت VISE اللي كيقرا سرعة المركبة الحقيقية من داخل اللعبة.

## التركيب

1. بني اللانشر (شوف `BUILDING.md`) ولا استعمل النسخة الجاهزة.
2. ركّب VISE الرسمي حدا `vodka.exe`، ومن بعد انسخ `scripts/mena_speed.luau` إلى مجلد `scripts` حدا `vodka.exe`.
3. شغّل اللانشر، ضغط **PLAY**، وداخل اللعبة (Borderless) ضغط **F4** للبانيل و**F5** لعداد السرعة.

## ملاحظات

- عداد السرعة كيبين `--` على رجليك ولا بلا VISE، بلا أرقام مزورة.
- الإعدادات كتسجل فـ `gta-vi-mena.ini` حدا اللانشر.

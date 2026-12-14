# Building APOLLO LAUNCHER

## Launcher (Windows x64, C++17, Win32 + GDI+)
`src/app.rc` references `icon.ico` beside it (generate with
`tools/make_icon.py`), or build without the resource step.

```sh
x86_64-w64-mingw32-windres src/app.rc -O coff -o app.res
x86_64-w64-mingw32-g++ -O2 -std=c++17 -mwindows \
  src/main.cpp app.res -o APOLLO-LAUNCHER.exe \
  -lgdiplus -lgdi32 -luser32 -lshell32 -lole32 -lpdh -ldxgi -lpsapi -lcomdlg32 -lwininet -lbcrypt -ldwmapi -static
```

## Integrated engine
The integrated engine is built from the pinned upstream commit
(see `engine/README.md`, GPL-3.0-or-later) plus `engine/patches/`. On Windows run
`engine/build-engine.ps1`; it clones the pinned upstream, applies
the patches and builds `dist/apollo-engine.exe`. Ship it in `engine/`
beside the launcher with its runtime DLLs and `shader-replace/`.

## Speedometer companion
Copy `scripts/apollo_speed.luau` into the VISE `scripts` folder beside
the engine. It publishes real vehicle speed for the F5 speedometer.

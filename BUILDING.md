# Building GTA VI MENA

Windows x64, C++17, Win32 + GDI+.

## MinGW-w64 (cross-compile or native)

The resource script `src/app.rc` references `icon.ico`. Place an `icon.ico`
next to `src/app.rc`, or skip the resource step and build without it
(the launcher then uses the default Windows icon).

```sh
# with icon
x86_64-w64-mingw32-windres src/app.rc -O coff -o app.res
x86_64-w64-mingw32-g++ -O2 -std=c++17 -mwindows -municode \
  src/main.cpp app.res -o GTA-VI-MENA.exe \
  -lgdiplus -lgdi32 -luser32 -lshell32 -lole32 -lpdh -ldxgi -lpsapi -lcomdlg32 -static

# without icon/resource
x86_64-w64-mingw32-g++ -O2 -std=c++17 -mwindows -municode \
  src/main.cpp -o GTA-VI-MENA.exe \
  -lgdiplus -lgdi32 -luser32 -lshell32 -lole32 -lpdh -ldxgi -lpsapi -lcomdlg32 -static
```

## MSVC

```bat
cl /O2 /std:c++17 /EHsc src\main.cpp /link /SUBSYSTEM:WINDOWS ^
  gdiplus.lib gdi32.lib user32.lib shell32.lib ole32.lib pdh.lib dxgi.lib psapi.lib comdlg32.lib
```

## Speedometer companion

Copy `scripts/mena_speed.luau` into the VISE `scripts` folder beside
`vodka.exe`. It publishes the real vehicle speed for the F5 speedometer.

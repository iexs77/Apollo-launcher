# Build the integrated APOLLO LAUNCHER / بناء النسخة المدمجة

EN: The integrated package (launcher + `engine\apollo-engine.exe`, no
external runtime) is built by GitHub Actions on `windows-latest`:
it checks out the pinned engine upstream, applies
`engine/patches/0001-remove-f9-f10.patch` (F9/F10 removed) and
`engine/patches/0002-compiling-overlay-apollo.patch` (Compiling
pipelines in the F4 panel design), builds the engine and the
launcher, and uploads `APOLLO-LAUNCHER-integrated.zip`.

The Muse GitHub integration cannot push workflow files
(`403 Resource not accessible by integration`), so the workflow
file must be uploaded once by the repo owner:

1. Open https://github.com/iexs77/APOLLO-LAUNCHER
2. **Add file → Upload files**
3. Drag `.github/workflows/build-engine.yml` from the V1.0.4 ZIP
   (keep the folder path `.github/workflows/`)
4. **Commit changes**
5. Open the **Actions** tab → **Build APOLLO LAUNCHER (launcher +
   integrated engine)** → **Run workflow** → **Run workflow**
6. Wait for the green check, open the run, download the
   **APOLLO-LAUNCHER-integrated** artifact
7. Unzip it: `APOLLO-LAUNCHER\APOLLO-LAUNCHER.exe` +
   `APOLLO-LAUNCHER\engine\apollo-engine.exe` — PLAY runs the game with
   no external runtime and no runtime-folder prompt. Save data dir
   is unchanged; shaders rebuild into `cache\` beside the launcher.

AR: الحزمة المدمجة كتبنى بـ GitHub Actions. ملف الـworkflow خاصو
يترفع مرة وحدة يدوياً من حساب صاحب الـrepo (الخطوات الفوق)،
من بعد Actions ← Run workflow، وحمّل الـartifact
**APOLLO-LAUNCHER-integrated**. الحفظ ما كيتبدلش، والشيدرز كيتعاودو
فـ `cache\` حدا اللانشر.

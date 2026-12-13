# Build the integrated GTA VI MENA / بناء النسخة المدمجة

EN: The integrated package (launcher + `engine\mena-engine.exe`, no
external runtime) is built by GitHub Actions on `windows-latest`:
it checks out the pinned engine upstream, applies
`engine/patches/0001-remove-f9-f10.patch` (F9/F10 removed) and
`engine/patches/0002-compiling-overlay-mena.patch` (Compiling
pipelines in the F4 panel design), builds the engine and the
launcher, and uploads `GTA-VI-MENA-integrated.zip`.

The Muse GitHub integration cannot push workflow files
(`403 Resource not accessible by integration`), so the workflow
file must be uploaded once by the repo owner:

1. Open https://github.com/iexs77/GTA-VI-MENA
2. **Add file → Upload files**
3. Drag `.github/workflows/build-engine.yml` from the V1.0.4 ZIP
   (keep the folder path `.github/workflows/`)
4. **Commit changes**
5. Open the **Actions** tab → **Build GTA VI MENA (launcher +
   integrated engine)** → **Run workflow** → **Run workflow**
6. Wait for the green check, open the run, download the
   **GTA-VI-MENA-integrated** artifact
7. Unzip it: `GTA-VI-MENA\GTA-VI-MENA.exe` +
   `GTA-VI-MENA\engine\mena-engine.exe` — PLAY runs the game with
   no external runtime and no runtime-folder prompt. Save data dir
   is unchanged; shaders rebuild into `cache\` beside the launcher.

AR: الحزمة المدمجة كتبنى بـ GitHub Actions. ملف الـworkflow خاصو
يترفع مرة وحدة يدوياً من حساب صاحب الـrepo (الخطوات الفوق)،
من بعد Actions ← Run workflow، وحمّل الـartifact
**GTA-VI-MENA-integrated**. الحفظ ما كيتبدلش، والشيدرز كيتعاودو
فـ `cache\` حدا اللانشر.

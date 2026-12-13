# GTA VI MENA — build the integrated engine (phase 1)
# Clones pinned upstream Vodka, applies our patches, builds mena-engine.exe.
$ErrorActionPreference = 'Stop'
$Commit = 'ad61e45734ef790fe2de3f16e425eb566e48fc2d'
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Src = Join-Path $Root 'upstream'
if (-not (Test-Path $Src)) {
  git clone https://github.com/skuza-oss/vodka.git $Src
}
git -C $Src fetch --quiet origin
git -C $Src checkout --quiet $Commit
git -C $Src checkout --quiet -- .
Get-ChildItem (Join-Path $Root 'patches\*.patch') | Sort-Object Name | ForEach-Object {
  git -C $Src apply $_.FullName
  Write-Host "applied $($_.Name)"
}
Push-Location $Src
cargo build --release -p larp
Pop-Location
$Dist = Join-Path $Root 'dist'
New-Item -ItemType Directory -Force $Dist | Out-Null
Copy-Item (Join-Path $Src 'target\release\larp.exe') (Join-Path $Dist 'mena-engine.exe') -Force
Copy-Item (Join-Path $Src 'LICENSE') (Join-Path $Dist 'LICENSE') -Force
Write-Host "OK: $Dist\mena-engine.exe"
Get-FileHash (Join-Path $Dist 'mena-engine.exe') -Algorithm SHA256

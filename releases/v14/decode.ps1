$ErrorActionPreference = "Stop"
$b64 = Get-Content -Raw "$PSScriptRoot\GTA-VI-MENA-v14.zip.b64"
[IO.File]::WriteAllBytes("$PSScriptRoot\GTA-VI-MENA-v14.zip", [Convert]::FromBase64String($b64))
Write-Host "Created GTA-VI-MENA-v14.zip"
Get-FileHash "$PSScriptRoot\GTA-VI-MENA-v14.zip" -Algorithm SHA256

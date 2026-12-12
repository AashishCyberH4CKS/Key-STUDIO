$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$pkgName = "KeyStudio-1.0.0-win64"
$pkgDir = Join-Path "dist" $pkgName
$zipPath = Join-Path "dist" "$pkgName.zip"

if (Test-Path $pkgDir) { Remove-Item -Recurse -Force $pkgDir }
if (Test-Path $zipPath) { Remove-Item -Force $zipPath }

New-Item -ItemType Directory -Force -Path $pkgDir | Out-Null

$exeSrc = "build\KeyStudio_artefacts\Release\KeyStudio.exe"
$dllSrc = "build\KeyStudio_artefacts\Release\libmp3lame.dll"

if (-not (Test-Path $exeSrc)) { throw "Missing $exeSrc. Run scripts/build.ps1 first." }
if (-not (Test-Path $dllSrc)) { throw "Missing $dllSrc. Run scripts/build.ps1 first." }

Copy-Item $exeSrc -Destination $pkgDir
Copy-Item $dllSrc -Destination $pkgDir
Copy-Item "README.md" -Destination $pkgDir
Copy-Item "THIRD_PARTY_LICENSES.txt" -Destination $pkgDir

Compress-Archive -Path "$pkgDir\*" -DestinationPath $zipPath -Force

Write-Host "Packaged portable release:"
Write-Host "  Folder: $pkgDir"
Write-Host "  Archive: $zipPath"

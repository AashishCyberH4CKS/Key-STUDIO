$ErrorActionPreference = "Stop"

$exe = "build\KeyStudio_artefacts\Release\KeyStudio.exe"
if (-not (Test-Path $exe)) {
    Write-Host "Release executable not found. Building first..."
    & powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Config Release
}

Start-Process $exe

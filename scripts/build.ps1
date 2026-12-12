param(
    [string]$Config = "Release",
    [string]$BuildDir = "build"
)

$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vsPath = $null
if (Test-Path $vswhere) {
    $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1
}
if (-not $vsPath) {
    $candidates = @(
        "C:\Program Files\Microsoft Visual Studio\2022\Community",
        "C:\Program Files\Microsoft Visual Studio\2022\Professional",
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise",
        "C:\Program Files\Microsoft Visual Studio\2022\BuildTools",
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools",
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community"
    )
    foreach ($c in $candidates) {
        if (Test-Path "$c\VC\Auxiliary\Build\vcvars64.bat") {
            $vsPath = $c
            break
        }
    }
}

if (-not $vsPath) {
    throw "Visual Studio C++ Build Tools not found."
}

$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
$cmakeExe = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmakeExe -and (Test-Path "C:\Program Files\CMake\bin\cmake.exe")) {
    $cmakeExe = "C:\Program Files\CMake\bin\cmake.exe"
}
if (-not $cmakeExe) {
    $cmakeExe = Join-Path $vsPath "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
}
$ninjaExe = (Get-Command ninja -ErrorAction SilentlyContinue).Source
if (-not $ninjaExe) {
    $ninjaExe = Join-Path $vsPath "Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
}

Write-Host "Using VS: $vsPath"
Write-Host "Using CMake: $cmakeExe"
Write-Host "Using Ninja: $ninjaExe"

$env:_CL_ = "/Z7"
$cmd = "`"$vcvars`" && `"$cmakeExe`" -S . -B `"$BuildDir`" -G Ninja -DCMAKE_MAKE_PROGRAM=`"$ninjaExe`" -DCMAKE_BUILD_TYPE=$Config && `"$cmakeExe`" --build `"$BuildDir`" --parallel"
cmd.exe /c $cmd
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
Write-Host "Build succeeded ($Config)."

$ErrorActionPreference = "Stop"

New-Item -ItemType Directory -Force -Path "ThirdParty" | Out-Null

if (-not (Test-Path "ThirdParty/JUCE/CMakeLists.txt")) {
    Write-Host "Cloning JUCE 7.0.12..."
    git clone --depth 1 --branch 7.0.12 https://github.com/juce-framework/JUCE.git ThirdParty/JUCE
} else {
    Write-Host "JUCE 7.0.12 already present."
}

if (-not (Test-Path "ThirdParty/lame/include/lame.h")) {
    Write-Host "Downloading LAME 3.100..."
    $tarPath = "ThirdParty/lame-3.100.tar.gz"
    curl.exe -L -s -o $tarPath "https://sourceforge.net/projects/lame/files/lame/3.100/lame-3.100.tar.gz/download"
    tar -xzf $tarPath -C ThirdParty
    Rename-Item "ThirdParty/lame-3.100" "lame"
    Remove-Item $tarPath
} else {
    Write-Host "LAME 3.100 already present."
}

Write-Host "Setup complete."

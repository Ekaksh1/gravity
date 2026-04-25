$root = Split-Path -Parent $MyInvocation.MyCommand.Path

$env:PATH = "C:\MinGW\bin;$env:PATH"

& "C:\MinGW\bin\g++.exe" `
    -fdiagnostics-color=always `
    -g `
    -std=c++17 `
    -DGLEW_STATIC `
    "$root\gravity_sim.cpp" `
    -o "$root\gravity_sim.exe" `
    -LC:/MinGW/lib `
    -lglew32s `
    -lglfw3dll `
    -lopengl32 `
    -lgdi32 `
    -luser32 `
    -lkernel32 `
    -lshell32 `
    -IC:/MinGW/include

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host "Build complete: $root\gravity_sim.exe"

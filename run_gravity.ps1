$root = Split-Path -Parent $MyInvocation.MyCommand.Path

$env:PATH = "C:\MinGW\bin;$env:PATH"

& (Join-Path $root "gravity_sim.exe")

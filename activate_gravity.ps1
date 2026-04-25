$root = Split-Path -Parent $MyInvocation.MyCommand.Path

$env:GRAVITY_ROOT = $root
$env:PATH = "C:\MinGW\bin;$env:PATH"
$env:CC = "C:\MinGW\bin\gcc.exe"
$env:CXX = "C:\MinGW\bin\g++.exe"
$env:C_INCLUDE_PATH = "C:\MinGW\include"
$env:CPLUS_INCLUDE_PATH = "C:\MinGW\include"
$env:LIBRARY_PATH = "C:\MinGW\lib"

Write-Host "Gravity environment activated."
Write-Host "Compiler: $env:CXX"
Write-Host "Project:  $env:GRAVITY_ROOT"

# Windows x64 build. Run with the MSYS2 UCRT64 toolchain on PATH.
param([int]$Jobs=8)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    python -m SCons "-j$Jobs" d1x=1 d2x=0 RC=windres sdl2=1 sdlimage=1 sdlmixer=1 lto=0 screenshot=png
    if ($LASTEXITCODE) { throw 'SCons failed' }
    python cockpit.py build/windows
    if ($LASTEXITCODE) { throw 'Cockpit conversion failed' }
    strip.exe -o build/windows/Descent-Cockpit.exe build/d1x-rebirth/d1x-rebirth.exe
    if ($LASTEXITCODE) { throw 'Strip failed' }
    Copy-Item windows/d1x.ini,windows/Readme.txt,COPYING.txt,GPL-3.txt build/windows/
    Copy-Item d1x-rebirth/d1x-rebirth.png build/windows/cockpit.png
    Write-Output 'Built build/windows. See windows/BUILD.md for runtime libraries.'
} finally {
    Pop-Location
}

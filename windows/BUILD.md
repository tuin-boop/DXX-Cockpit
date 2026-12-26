# Building DXX-Cockpit on Windows x64

The desktop target uses the D1 engine, SDL2 and OpenGL. The Android instructions in the upstream README are for the original Quest project.

1. Install the MSYS2 UCRT64 toolchain with GCC, binutils, pkgconf, PhysFS, libpng, SDL2, SDL2_image and SDL2_mixer development packages. SDL2 compatibility packages work. Put the UCRT64 bin directory on PATH and point PKG_CONFIG_PATH at its lib/pkgconfig directory. A short checkout path without spaces is recommended.
2. Install Python 3 and run `python -m pip install scons numpy pillow` in your build environment. Ensure `python`, `g++`, `windres`, `strip` and `pkg-config` use the intended toolchain.
3. Run `.\windows\build.ps1` from PowerShell at the repository root. The script runs SCons and converts the bundled upstream cockpit model to `build/windows/pyro.bin`. It also creates a stripped executable and copies the default configuration, sample icon and documentation.
4. For local testing, keep the matching UCRT64 DLL directory on PATH. For a portable copy, the easiest approach is to extract the matching [Windows release](https://github.com/tuin-boop/DXX-Cockpit/releases) and replace its executable and pyro.bin with your build. Keep all runtime libraries and license notices together.
5. Set the game data folder in `d1x.ini` as described in the [player guide](Readme.txt).

Steam Audio 4.8.1 and libmpv are loaded at runtime. The headers are in the source tree. Use the x64 phonon.dll from [Steam Audio](https://github.com/ValveSoftware/steam-audio/releases/tag/v4.8.1) for spatial audio and the [LGPL libmpv build](licenses/mpv/Source.txt) for media. The game supports the standard mixer and PNG monitor without them.

For the source and build instructions inherited from DXX-Rebirth, see [INSTALL.markdown](../INSTALL.markdown).

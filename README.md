# DXX-Cockpit

Fly the Pyro-GX in the original **Descent** from a 3D cockpit on a Windows PC. Look down at the radar, follow a missile to impact, or turn to check your surroundings without changing where the ship fires. No VR headset required.

**Original VR remaster by [spreadfire](https://github.com/spreadfirestudio).** This desktop adaptation by [tuin-boop](https://github.com/tuin-boop) builds on [DXX-Reality 1.0.0](https://github.com/spreadfirestudio/dxx-reality/tree/a5f3ceee432a427396e250083eb209c7e4985de2), including its Pyro-GX cockpit, renderer and effects. DXX-Reality is based on [DXX-Rebirth](https://github.com/dxx-rebirth/dxx-rebirth). Parallax Software created Descent.

[Download for Windows x64](https://github.com/tuin-boop/DXX-Cockpit/releases/latest) · [Player guide](windows/Readme.txt) · [Build from source](windows/BUILD.md) · [Original credits](README.DXX-Reality.md#credits-and-licenses)

## Getting started

1. Extract the entire Windows ZIP into a writable folder. Keep the executable, DLLs and `pyro.bin` together.
2. Place `DESCENT.HOG` and `DESCENT.PIG` from your copy of Descent 1 in `C:\Descent`. To use another folder, edit the `-hogdir` entry in `d1x.ini`. Game data is not included.
3. Launch `Descent-Cockpit.exe` and choose **New Game**. Use **F3** to return to the full cockpit if needed.

Use a 64-bit Windows PC with OpenGL 3.3 compatibility support. The optional media player also needs the Vulkan loader supplied by graphics drivers.

## Music volume

Under **Options → Sound Effects & Music**, use Left and Right for fine adjustments in steps of 1/128. Space raises the volume ten steps and Backspace lowers it ten steps. The slider shows the percentage and keeps your previous setting.

## Single-player respawns

The ship counter shows spare lives. Each single-player respawn uses one.
With no spares left, the next fatal hit ends the game. Collect extra-life
pickups or earn another ship every 50,000 points.

You respawn at the entrance with your weapons, ammo, upgrades, keys, score
and rescued hostages. The level stays as you left it. You get 100 shields,
at least 100 energy and three seconds of protection. If the reactor is
down, respawning restarts the escape countdown with at least two minutes left.

## Robot Archive
Choose Robot Archive from the main menu to inspect the 3D models in your
Descent data files. The full game includes 24 entries, including both bosses.
Use Left/Right, the mouse wheel or Prev/Next to browse. Drag with the left
mouse button or use WASD to rotate. Space toggles automatic rotation.
R resets the view. Escape or right-click returns to the main menu.

The archive uses the game's base shield and score values. Field reports
and pilot notes draw on the original PTMC briefings and Insectoid's
Descent robot guide at https://www.budwin.net/insectoid/dos/descent/d1robots.html

## Flying from the cockpit

| Control | Action |
| --- | --- |
| Hold Alt and move the mouse | Look around independently of steering. Release Alt to recenter and reset zoom. |
| Hold Alt with the Vulcan selected (2) | Aim the underslung Vulcan turret with the mouse and use primary fire, even directly behind you. Available in single-player outside demos. |
| Scroll wheel | Zoom in or out, including while looking at the instruments. |
| O | Toggle rotating cockpit tips in single-player. The two amber strips show a control and its function. The game remembers your choice. |
| Y | Cycle the left monitor. Starts on radar. |
| U | Cycle the right monitor. Starts on secondary weapons. |
| Hold Tab and move the mouse | Orbit the ship in third person. Tap Tab for the automap. |
| Shift+1 | Select lasers and cycle volleys, alternating pairs (quad only) and single barrels. Works while firing in single-player. |
| 7 | Switch between homing and guided missiles. Use secondary fire to launch, then steer with the mouse. Press 7 again in flight to release guidance. |
| Hold H | Convert 5 energy into 5 shields per second in single-player. Stops at 100 energy or 200 shields. |
| Hold F briefly | Toggle the forward-facing ship light. |
| Backtick | Open the single-player console. Tab lists commands. Cheats reset your score. |
| Print Screen | Save a PNG in the screenshots folder. |

Both screens independently cycle through **radar, enemy info, primary weapons, secondary weapons, rear view, media and missile camera**. Choose different modes or mirror one feed. Unavailable media is skipped. Radar and enemy info are single-player features. Enemy info follows the last robot you damaged, showing its rotating model, threat estimate, shields and armament.

Select missile camera on either screen to reserve it for launches. If neither screen is reserved, a missile temporarily takes over the right screen. Press U to override the automatic camera.

Both monitors use a short CRT sweep when weapons, missiles or camera feeds change. With radar enabled, selecting the Vulcan briefly shows how to enter the turret camera.

The seat responds to acceleration, braking, strafing and impacts. Switch to third person to see the engines fire under thrust. Missile exhaust lingers in the tunnels, Fusion bolts grow as you charge, and Spreadfire and Plasma hits cast blue and green light.

**Options → Graphics Options → Remastered effects** controls procedural texture upscaling up to 4×, lighting, particles, reflections and cockpit motion. Restart after changing texture resolution. The upscaler uses the original game artwork.

**Options → Cockpit media → Choose file** accepts local PNG, MP4, WebM and MP3 files. Wide images and videos fill the monitor with a centered crop. The MP3 display shows the filename and playback progress.

## Credits and terms

- [spreadfire](https://dxx-reality.net/) made the original DXX-Reality VR project. See the [original README](README.DXX-Reality.md) for the author's full acknowledgments.
- Thanks to Parallax Software, the DXX and DXX-Rebirth contributors, and the developers of the libraries used here, including SDL, PhysFS, Steam Audio and libmpv.
- DXX-Cockpit is an independent, non-commercial fan modification. Please report desktop issues [here](https://github.com/tuin-boop/DXX-Cockpit/issues).

The original Parallax license and DXX-Rebirth GPLv3 exception apply. Read [COPYING.txt](COPYING.txt) and [GPL-3.txt](GPL-3.txt) before redistributing. Third-party components retain their own licenses. The Windows ZIP includes their notices.

DXX-Cockpit | Descent 1 for Windows
Desktop adaptation by tuin-boop
Original DXX-Reality VR remaster and cockpit by spreadfire
https://github.com/spreadfirestudio/dxx-reality
Built on DXX-Rebirth and the original Descent by Parallax Software
Source and desktop issues https://github.com/tuin-boop/DXX-Cockpit

Run Descent-Cockpit.exe and choose New Game. Press Esc to skip the briefing.
Keep the executable, configuration, libraries and pyro.bin together.
The game reads DESCENT.HOG and DESCENT.PIG from C:\Descent.
Edit d1x.ini to change the data folder or remove -nojoystick to enable controllers.

For original MIDI music, select Built-in/Addon music in Sound & Music.
The game reads the songs from your DESCENT.HOG and uses the Windows
General MIDI instrument bank through SDL_mixer, with native MIDI as a
fallback. No separate soundtrack files are needed.

In the full cockpit, hold either Alt key and move the mouse to look around.
Release Alt to look straight ahead. The aiming reticle hides during free look.
The Vulcan has its own turret view. Other weapons fire forward. F3 cycles cockpit layouts.
Choose full cockpit to use the remastered lighting and Alt free look.

Cockpit tips
Press O in the single-player cockpit to turn tips on or off. The left
energy strip shows the control and the right shows what it does. Tips
appear for six seconds, then the gauges clear for four seconds. The
setting is saved and can also be changed under Remastered effects.

Laser firing styles
Press Shift+1 to select your current laser and cycle firing styles, even
while holding Ctrl to fire. With twin lasers, alternate left and right at
twice the volley rate. With quad lasers, fire top and bottom pairs at twice
the rate or individual barrels at four times the rate. Press Shift+1 again
to return to full volleys. Laser level, bolt damage and sustained energy
use stay the same. A new ship starts in volley mode. Single-player only,
outside demo recording and playback.

Guided missiles
In single-player, each homing missile pickup or four-pack has a 50% chance
to become a guided pickup. Look for a silver missile with a red nose and
blue bands. You can carry 10 guided missiles separately from homing ammo.
Press 7 to switch between homing and guided missiles. The right monitor
shows the selected guided missile and ammo. Launch with secondary fire.
Steer with the mouse or your normal turning controls. The camera returns
when the missile hits or expires after 12 seconds. Press 7 during flight
to return early and let the missile continue straight. Your ship can still
take damage. Manual guidance is disabled in multiplayer and demos.

Shield converter
Hold H in single-player to transfer 5 energy to shields per second at 1:1.
The yellow energy center sound plays during transfer. Release H to stop. The converter keeps 100 energy in reserve and stops
at 200 shields.

Vulcan turret
In the full 3D cockpit during single-player flight, select the Vulcan
(default 2) and hold Alt. The camera sits under the six rotating barrels.
Move the mouse to aim through 360 degrees, including to either side and
directly behind. The mount can depress nearly vertically. Its upward
travel is limited by the hull. Fire with your usual primary fire button.
The sight displays ship-relative bearing and remaining Vulcan ammunition.
Release Alt to return to the cockpit, reset zoom and fire forward again.
Other weapons keep standard free look. The turret is disabled in multiplayer
and during demo recording and playback. Hold Tab to see the gun under
the ship in the external view.

Cockpit media
Press F2 in flight or open Options > Cockpit media > Choose file.
Choose a local PNG, MP4, WebM or MP3. One file fills the media slot.
Landscape photos and videos fill the monitor with a centered crop.
PNG files can be up to 8192 per side and 32 MP. Transparency is supported.
An MP3 displays its filename, elapsed time and progress. Long names scroll.
Media loops. U pauses playback when switching away and resumes it on return.
Use the Music volume slider for playback. Media with audio pauses the
level soundtrack. Silent video without an audio track leaves it playing.
The selected path is saved in cockpit-photo.txt. If the file moves, choose
it again. Use cockpit.png restores the default picture. Hide media skips
the slot. The ZIP includes only the supplied D1X icon as a sample.
Video and audio use the bundled LGPL build of libmpv. See licenses/mpv.
The player requires the Windows Vulkan loader provided by graphics drivers.

Energy weapons
With particles enabled in the 3D cockpit, charging the Fusion Cannon
grows the white core, twin violet trails and purple impact burst.
Smart Missile children keep their green volumetric bursts. Spreadfire
shots make small blue flashes. Plasma hits use a compact green flash
with a wider spray of green sparks. Both cast matching light when
coloured dynamic lighting is enabled.
Laser hits are tinted to the colour of the bolt.

Engine exhaust and volumetric explosions
Hold Tab in the single-player cockpit and accelerate forward to see
both engines flare. Move the mouse for a side view. The jets respond
to thrust and cut out when you coast.
Missiles, proximity mines and destroyed robots produce 3D fireballs,
expanding shock fronts, sparks and embers. Weapon power and blast radius
set the size. Smart Missiles include a portion of their homing payload.
Each green Smart Missile projectile ends in its own smaller volumetric
plasma burst with green sparks and a flash on nearby surfaces.
Robot explosions scale with starting shields and body size. The Mega
Missile remains the largest. Damage and blast radius are unchanged.
These effects use the Particles setting in Remastered effects.

Weapon effects
Missile motors throw a flickering jet and leave a drifting exhaust trail.
Repeated launches and explosions build up clouds that thin out over
several seconds. The Vulcan releases lighter, shorter puffs at the
muzzle. Adjust Particles in Remastered effects to change their intensity.

External camera
In the single-player 3D cockpit, hold Tab and move the mouse to orbit
your ship. Release Tab to return. Tap Tab for the automap.
Cockpit zoom
Scroll forward to zoom in and back to zoom out. Six wheel clicks double
the magnification. Hold Alt to look around while zoomed, including down
at the monitors. Releasing Alt centers the view and restores normal zoom.
The Tab camera keeps its own framing. Competitive multiplayer retains
the default field of view.

Single-player console
During flight, press the backtick key (`) to pause and open the console.
Press Tab for the command list and Tab again to resume typing. Enter runs
a command. Esc or backtick closes the console. Using a cheat resets your
score. Viewing the guide and running status do not affect your score.

god          Toggle invulnerability without the permanent shield glow
weapons      All guns, quad lasers, maximum ammo and energy
ammo         Refill Vulcan ammo and secondary weapons
energy       Restore energy
shields      Restore shields
keys         Get all three keys
life         Add a life (limit 50)
cloak        Toggle timed invisibility
rapidfire    Toggle rapid fire
noclip       Toggle flight through walls
turbo        Toggle turbo speed
ceasefire    Toggle the suspension of robot fire
status       Show toggle states (1 is on)
help         Show the command list

Volumetric lighting
In the full cockpit, hold F for 0.2 seconds to toggle the wide ship-mounted
light. It stays on after release. Hold F again to switch it off. It points
straight ahead even during Alt mouse look. Door and wall lamps cast colored
light shafts and illuminate drifting dust.
Tap F to launch a flare if F is assigned to flares. The light is visual
only and costs no ship energy. Volumetric light, Airborne dust and
Flashlight brightness have independent sliders in Remastered effects.
A flashlight brightness of zero restores normal F key behavior.

Canopy and lighting
The canopy reflects the live instruments, including the radar and cameras.
The LOCK lamp pulses when a homing missile is tracking you. Losing shields
can trigger brief blue arcs. Nearby explosions light the cabin. The
invulnerability field sparkles. Firing and acceleration move the cockpit
without affecting aim. Adjust glare separately from tint. Glass reflections,
dust and scratches, damage arcs, explosion light, recoil, engine vibration
and soft shadows each have a slider under Remastered effects.
Soft shadows use rounded approximations for up to eight nearby robots and
projectiles. Enable per-pixel lights for shadows and bump detail for shading
from the mine lighting. Set any of the new sliders to zero to disable it.

Cockpit monitors
Both screens use a short CRT sweep when weapons or camera feeds change.
Y toggles the left screen between radar and primary weapon information.
With radar enabled, switching primary weapons shows the new weapon for
1.5 seconds. The Vulcan also shows an Alt camera tip for three seconds
before radar returns. Print Screen saves a PNG in the screenshots folder.
The single-player radar tracks robots within 200 game units, including
through walls. Forward is up. Gold marks the nearest robot.
Round dots are within 4 units of your height. Triangles point up for robots
above you and down for robots below you, relative to your ship. BRG is clockwise
bearing in degrees and RNG is distance. + and - indicate above and below.
U cycles the right monitor from secondary weapons to rear camera to media
and back. Changing secondary weapons during rear view or media playback
shows the weapon and ammo for 1.5 seconds before the feed returns.
Firing a concussion, homing,
smart or mega missile switches to its forward camera until impact or expiry.
The newest launch takes priority. The previous display returns afterward.
U can override a missile feed. Proximity mines do not activate the camera.

Laser hits cause a short vibration. Nearby rocket explosions cause a stronger
shake that scales with blast damage. Seat motion controls the intensity.

The cockpit leans into turns and gently levels out when you straighten up.
Hold Alt to look around independently during these movements.
Seat motion adds a backward push under acceleration, a forward lean under
braking, lateral and vertical movement during strafing, and a jolt on impact.
Both sliders default to 5. Set either to 0 to disable that effect.
Your aim and steering are unchanged. If a pilot has no keyboard binding for
slide up or down, the game also accepts C or X respectively when that key
is unused by flight and weapon controls. This does not edit the pilot file.

Choose Options > Graphics Options > Remastered effects to adjust lighting,
bloom, edges, particles, the canopy, screen glare and power-up effects.
Close the menu to save remaster.ini beside the game. Restart after changing
texture resolution. Steam Audio is intended for stereo headphones. If its
library is unavailable the game can still use the standard sound mixer.

This version adds directional hull highlights, dashboard reflections,
a translucent cockpit while cloaked and a pulsing field for invulnerability.
Robot lights and edges, smoother projectiles and explosions, escape lighting,
terrain and planetary atmosphere use code from the supplied Quest version.
The desktop shaders adapt these effects to a single monitor.

New pilot defaults
Mouse steers. W/S fly forward and backward.
Left Shift is the slide modifier. A/D slide sideways, C/X slide up and down.
Q/E roll. Ctrl fires primary, Space fires secondary, R looks back, Tab opens the map.
Existing pilots retain their saved bindings. Use Options to change controls.

This desktop adaptation uses the supplied Pyro-GX v31 model and DXX-Reality's
procedural texture enlargement, relief maps, per-pixel lighting, particles,
haze and glow. The cabin uses adapted glass and lighting shaders. The desktop
engine handles menus and cutscenes. OpenGL 3.3 compatibility support is needed.
Unsupported cockpit modes from other engines fall back to the full 3D cockpit.
The HD briefing can use images larger than the window.

Local adaptation of DXX-Reality and DXX-Rebirth for non-commercial use.
See COPYING.txt, GPL-3.txt and licenses for acknowledgements and terms.

Steam Audio 4.8.1 (phonon.dll), Valve Corporation, Apache License 2.0.
See licenses/SteamAudio for the license and third-party notices.

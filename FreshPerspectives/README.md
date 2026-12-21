# Fresh Perspectives

New ways to see and cross the city in Marvel's Spider-Man Remastered (PC, `Spider-Man.exe` 4.0630.0.0 only): a camera flight into the map, a cinematic
idle camera and a camera that treats walls as the floor.

- **Map flight:** opening the map lifts the camera up and out above Spider-Man before the map appears; closing the map brings it back down.
- **Idle camera:** after a chosen time without input, the camera pulls back and circles Spider-Man through a series of shots, with the HUD faded out and
  letterbox bars.
- **Surface camera:** the wall Spider-Man crawls or runs on becomes the camera's floor.

Everything is set in **MODS > FRESH PERSPECTIVES** (pause menu), and each part has its own switch. Wall running in every direction and the wall slide are a separate
mod, [Wall-Running Unlocked](../WallRunningUnlocked/README.md); the two work alone or together.

## Install

1. Install Overstrike 1.8.1 and, in its settings for the game, turn on **Enable .script support** and **Add '-scripts' to commandline.txt**.
2. Add `FreshPerspectives.script` to Overstrike, enable it and press **Install mods**.

Back up your saves before you try any mod.

## Settings

### Map flight

| Row | Choices |
|---|---|
| MAP FLIGHT | on (default) / off |
| PRESET | CUSTOM, CLASSIC (default), THE SWITCH, SNAP, CINEMATIC, ACROBAT, ROLLERCOASTER, SPY PLANE, LAZY DAY, SURPRISE ME. CUSTOM keeps the player's own mix while the presets are tried |
| TAKEOFF SPEED / LANDING SPEED | BLINK to GLACIAL (landing can copy the takeoff) |
| ALTITUDE | ROOFTOP (35 m), WATER TOWER (90 m), SKYLINE (220 m), HELICOPTER (400 m), SATELLITE (750 m) |
| VIEW AT THE TOP | STRAIGHT DOWN, TOP-DOWN, ISOMETRIC, OVER THE HORIZON |
| TAKEOFF STYLE | SMOOTH, STEADY, SLINGSHOT, RUBBER BAND, BUNGEE, WARP, SATELLITE STEPS, LAUNCH ARC, THE SWITCH |
| LANDING STYLE | REWIND, GENTLE, DIVE BOMB, FEATHER, BOUNCE |
| HANG TIME | NONE, ONE BEAT, TAKE IT IN |
| MAP FADE | on (default) / off: a short fade to black where the flight meets the map |
| CORKSCREW | off, one or two whole turns, one reversed |
| CAMERA ROLL | off, BANK, BARREL ROLL |
| SWING ARC | straight up, or swinging 35 or 90 degrees to either side half way |
| HIGH WINDS | CALM to STORM |

### While idle

| Row | Choices |
|---|---|
| IDLE CAMERA | on (default) / off |
| IDLE DELAY | 10, 20 or 30 seconds (default), 1, 2 or 5 minutes |
| IDLE HUD | FADE OUT (default) / KEEP |
| IDLE SHOTS | VARIETY (default), or only ORBIT, LOW ANGLE, WIDE or CLOSE UP |
| SHOT LENGTH (variety only) | 8, 12 (default), 20 or 30 seconds |
| PERCH AND WALL SHOTS | on (default) / off |
| LETTERBOX | OFF, SLIM (2:1), CINEMA (2.39:1, default) |

### On walls

| Row | Choices |
|---|---|
| SURFACE CAMERA | on (default) / off |
| TILT DELAY | NONE, 0.3, 0.6 (default), 1 or 1.5 seconds on a wall before the camera tilts |

Choices are saved to `Documents\Marvel's Spider-Man Remastered\FreshPerspectives\FreshPerspectives.ini`. Log: `scripts\FreshPerspectives.log` in the game folder.

## Map flight

THE SWITCH swings the camera up to 9 m directly above Spider-Man, turning 150 degrees, then jumps three times to higher viewpoints (the last one drifts up
to the chosen altitude) before the map opens. Closing the map runs the same path downward and ends by swinging round behind Spider-Man. Each jump has an
eased flash of over-exposure, and the picture goes into a soft haze everywhere except around the middle of the screen. The angle, landing style,
corkscrew, roll, arc and wind rows do not apply to it, and are hidden while it is chosen.

## Idle camera

Input means a held key or mouse button, a moving pointer, or any controller input (XInput, a PlayStation controller read over HID, or the game's own
movement, camera and button actions, which also cover a controller under Steam Input). The idle camera only starts while the normal follow camera is live and no menu is open. It drifts out over 3.5
seconds; any input brings it back in 0.45 seconds.

The shots circle a point on Spider-Man, measured from the surface underneath: the ground, a perch (a lower look from beneath and a wider view over the
city) or a wall, which the camera treats as the floor.

## Surface camera

The camera follows the wall while Spider-Man crawls or runs on it and returns to level shortly after. Surfaces that face downward are not followed, and
vaulting over the top of a wall levels the view at once. Corners are left to the player.

## Known limits

- Only the direct map button flies. Opening the pause menu and switching to the map tab does not.
- The map flight and idle camera run only while the normal follow camera is live (not mid-fight or in a cutscene).
- Coming back from the map, the game can sometimes keep a tilted view.
- The mod's cameras do not collide with buildings: a close or low idle shot can pass through nearby geometry, and high flights may show the city streaming in.
- The map fade, the haze of THE SWITCH and the letterbox are drawn over the finished frame, so the haze covers the HUD too. HDR output is untested.
- The surface camera leaves corners to the player: the camera may need turning by hand.

## Compatibility

Camera mods that only change data (distance, field of view, offsets) have been used alongside. Wall-Running Unlocked is meant to run alongside too. Another script
mod that hooks the same game functions may leave one of the features switched off; the log says which.

## How it works

| File | What |
|---|---|
| `src/main.cpp`, `flight.*` | The map flight and the idle camera's timing |
| `src/idlecam.*` | The idle shots (pure math, tested offline) |
| `src/screenfx.*` | The haze, flash, fade and letterbox, drawn at Present |
| `src/hudfade.*` | Hiding and restoring the HUD |
| `src/surfacecam.*` | The camera's reference frame on walls |

The game knowledge behind it is in [docs/internals](../docs/internals/README.md).

## Build

`build.cmd` builds and packs `FreshPerspectives.script` and copies it to Overstrike's Mods Library. `tests\run.cmd` checks the flight and idle-shot math
offline. `tests\fx_run.cmd <picture.rgba> <folder>` runs the screen effects on a real swap chain and reads the frames back.

## Credits

- The camera method (the follow camera's commit, the transform layout and the position setter) is from **Ilya Mezerowsky's SpidyVR**
  (https://github.com/IlyaMez/SpidyVR, GPL-3.0). The menu tab uses the repository's shared `common/modmenu`, which follows the same author's method.
- The idea of a camera that rotates with the surface, and an early lead on where to look, came from **ButtersTM's Actor Relative Camera** for
  Marvel's Spider-Man 2. No code from it is used.
- MinHook by Tsuda Kageyu.

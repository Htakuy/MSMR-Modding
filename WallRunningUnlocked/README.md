# Wall-Running Unlocked

Wall running in every direction, a wall slide and a charged wall jump for Marvel's Spider-Man Remastered (PC, `Spider-Man.exe` 4.0630.0.0 only).

- **Free wall run:** wall runs go in any direction, downward included, steered relative to the camera, with the climbing run animation throughout.
- **Wall slide:** holding dodge on a wall, clinging, perched or mid-run, slides Spider-Man down it; jump launches off.
- **Charged wall jump:** holding jump on a wall charges the jump off it, or the web pull-up; letting go releases it.

Everything is set in **MODS > WALL-RUNNING UNLOCKED** (pause menu), and each of the three has its own switch.

## Install

1. Install Overstrike 1.8.1 and, in its settings for the game, turn on **Enable .script support** and **Add '-scripts' to commandline.txt**.
2. Add `WallRunningUnlocked.script` to Overstrike, enable it and press **Install mods**.

Back up your saves before you try any mod.

## Settings

| Row | Choices |
|---|---|
| FREE WALL RUN | on (default) / off. Off is the game's own wall running, animations included |
| WALL SLIDE | on (default) / off |
| SLIDE SPEED | SLOW, NORMAL (default), FAST, VERY FAST |
| CHARGED WALL JUMP | on (default) / off. Off is the game's own jump, on press |
| CHARGE STRENGTH | LIGHT, MEDIUM (default), STRONG, EXTREME |
| CHARGE TIME | 0.4, 0.7 (default), 1 or 1.5 seconds of holding for a full charge |

Choices are saved to `Documents\Marvel's Spider-Man Remastered\WallRunningUnlocked\WallRunningUnlocked.ini`. Log: `scripts\WallRunningUnlocked.log` in
the game folder.

## Free wall run

The stick is read against the camera on the wall's plane, so forward means "forward on screen", downward included. As a run starts downward from a crawl,
the camera is held for about a second; the camera stick or the mouse takes it back at once. A landing from a swing plays the game's sideways intro before Spider-Man
turns into the run.

## Wall slide

Hold dodge while clinging to, perched on or running on a wall to slide down it; no direction is needed. The movement stick or keys move Spider-Man across
the wall, and jump launches away from it, at any point of the slide or as it ends. Letting go while still holding the wall-run button carries on running. Ledges and corners end a slide as they end a
wall run.

A slide that starts out of a wall run takes the side the run was leaning to, so it can face the other way from a slide started from a crawl.

With the wall slide on, dodge no longer jumps off walls (jump still does). The slide works on controller and on keyboard and mouse, and follows the
game's own dodge binding.

## Charged wall jump

On a wall, jump acts when it is **let go**. A tap (under 0.15 seconds) is the game's own jump; a longer hold adds to it, up to a full charge.

- **Off the wall** (from a crawl, a perch, a slide or a level run): mostly extra distance, with a little height.
- **Web pull-up** (jumping while running up): extra climb, timed to the moment Spider-Man pulls on the web.

The camera keeps Spider-Man in view through a charged jump and then eases back to the game's own.

## Known limits

- A charge released while a web pull-up is still playing adds no extra strength.
- The charged distance is added directly to Spider-Man's position, so a strong charge may carry Spider-Man into nearby geometry.
- The body can clip into the wall during some turns, and pulling backward at the start of a run from a downward-facing crawl does not always turn cleanly.
- The camera may need turning by hand after a corner. [Fresh Perspectives](../FreshPerspectives/README.md) has a camera that treats the wall as the floor.
- As a downward run starts from a crawl, the camera is held for about a second. The camera stick or the mouse releases it early.
- The mod is built around Peter Parker's animations. Story sections played as other characters are untested.

## Compatibility

Mods that replace the same wall-run animations are overridden while FREE WALL RUN or a wall slide is on. The mod is meant to run alongside Fresh
Perspectives.

**Web Throw** (LasVo) works alongside from version 1.0.1; checked with Web Throw 1.0. With 1.0.0, whichever of the two started second lost its features.
Both mods use the game's movement-stick function: Wall-Running Unlocked now hooks it once Spider-Man is in the world, on top of Web Throw's hook.

Another script mod that hooks the same game functions may still leave one of the features switched off; the log says which.

## How it works

| File | What |
|---|---|
| `src/wallrun.*` | Steering, body orientation and the downward limit |
| `src/clips.*` | Swapping wall-run animations in memory; no game files are changed |
| `src/slide.*` | The wall slide: input, start and jump |
| `src/charge.*` | The charged wall jump: input, the held-back press and the strength |
| `src/camerahold.*` | Holding the camera as a downward run starts, and following a charged jump |

The game knowledge behind it is in [docs/internals](../docs/internals/README.md).

## Build

`build.cmd` builds and packs `WallRunningUnlocked.script` and copies it to Overstrike's Mods Library.

## Credits

- The camera method used to hold the view and follow a jump (the follow camera's commit and the position setter) is from **Ilya Mezerowsky's SpidyVR**
  (https://github.com/IlyaMez/SpidyVR, GPL-3.0). The menu tab uses the repository's shared `common/modmenu`, which follows the same author's method.
- MinHook by Tsuda Kageyu.

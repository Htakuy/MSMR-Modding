## Wall-Running Unlocked 1.0.1

A compatibility fix: **Wall-Running Unlocked now works together with Web Throw.**

> Back up your saves before you try any mod.

### Fixed

- With Web Throw (LasVo) installed, free wall running, the wall slide and the charged jump did not work. The two mods now run side by side (checked with Web Throw 1.0).

Nothing else changes from 1.0.0. To update, replace the old `WallRunningUnlocked.script` in Overstrike with this one and press **Install mods**; settings are kept.

### Free wall run

- Wall run in any direction, including diagonally and straight down, with Spider-Man's body turned into the run.
- Steering follows the camera: forward on the stick is forward on screen.

### Wall slide

- Hold dodge on a wall, clinging, perched or mid-run, to slide down it. No direction needed; the movement stick or keys steer.
- Four slide speeds.
- Jump launches away from the wall at any point of the slide. Letting go while still holding wall run carries on running.
- Works on controller and on keyboard and mouse, with the game's own dodge binding.
- Dodge no longer jumps off walls; jump still does.

### Charged wall jump

- Hold jump on a wall to charge, and let go to launch. A tap is the usual jump.
- Off the wall, a charge buys distance; running up, it makes a bigger web pull-up, timed with the pull.
- The camera follows Spider-Man through the jump.
- Four strengths and four charge times.
- Jump on a wall now acts when you let go.

Each has its own switch in MODS > WALL-RUNNING UNLOCKED (pause menu). For camera features, see the companion mod, Fresh Perspectives.

### Known issues

- A charge released while a web pull-up is still playing adds no extra strength.
- A strong charge may carry Spider-Man into nearby geometry.
- Spider-Man can clip into the wall during some turns.
- Pulling backward at the start of a run from a downward-facing crawl does not always turn cleanly.
- The camera may need turning by hand after a corner.
- A slide that starts out of a wall run takes the side the run was leaning to, so it can be a mirror image of a slide started from a crawl.
- Mods that replace the same wall-run animations are overridden while Free Wall Run or a wall slide is on.
- Other script mods that hook the same game functions may leave one of the features switched off; the log says which.

### Not tested

- Controllers other than the DualSense, including Xbox controllers, the Steam Deck and a controller under Steam Input.
- Story sections played as characters other than Peter Parker.
- The charged wall jump, and sliding without a direction, with keyboard and mouse.
- Controller vibration while charging.

### Requirements

- Marvel's Spider-Man Remastered, **`Spider-Man.exe` version exactly 4.0630.0.0**.
- Overstrike 1.8.1 with **Enable .script support** and **Add '-scripts' to commandline.txt** on.

### Credits

Camera method from Ilya Mezerowsky's SpidyVR (GPL-3.0). MinHook by Tsuda Kageyu.

### Files

SHA-256 of WallRunningUnlocked.script: __SHA256__

# Aimed Webs

Webs and web zips that go where you aim, for Marvel's Spider-Man Remastered (PC, `Spider-Man.exe` 4.0630.0.0 only).

- **Marker:** a marker shows the point the camera is aimed at, on walls, roofs and ledges, up to 150 m away.
- **Webs to the marker:** in the air, a web attaches at the marker.
- **Zip to the marker:** the game's zip-to-point press zips Spider-Man to the marker, landing on the surface there at any angle.

Everything is set in **MODS > AIMED WEBS** (pause menu). Aimed Webs works on its own; it is made to run beside saltyb's **Definitive Swinging**, which keeps
the triggers, the web hold and the hand animations while Aimed Webs chooses where the webs go.

## Install

1. Install Overstrike 1.8.1 and, in its settings for the game, turn on **Enable .script support** and **Add '-scripts' to commandline.txt**.
2. Add `AimedWebs.script` to Overstrike, enable it and press **Install mods**.

Back up your saves before you try any mod.

## Settings

| Row | Choices |
|---|---|
| AIMING | on (default) / off. Off: webs and zips are the game's own, and the rows below do nothing |
| WALL ZIPS | on (default) / off. Off: the zip press does nothing at the marker (the game's own ledge zips still work), and the marker shows only in the air |
| REACH | 40, 60, 100 (default) or 150 m: how far away the marker can land |
| FALLBACK | NO FALLBACK (default) / GAME: what a web in the air does when no marker is showing. NO FALLBACK fires nothing, so every web goes where you aim |
| MINIMUM HEIGHT | ANY (default), 1, 3 or 6 m above Spider-Man: how high a marker must be to take a web. A lower marker still takes a zip |

Choices are saved to `Documents\Marvel's Spider-Man Remastered\AimedWebs\AimedWebs.ini`. Log: `scripts\AimedWebs.log` in the game folder.

## The marker

The marker is the game's own zip-to-point marker. Each frame it goes to the first of these that applies:

1. a ledge, wall or perch point the game found itself, **if** it lies near the centre of the screen (within 12 degrees of where the camera looks) and within REACH;
2. otherwise, the point the camera is aimed at, found with a ray up to REACH away.

The game's own targets are found from Spider-Man's movement and the stick, not from the camera, so they can lie beside or behind Spider-Man; off-centre ones are
passed over. Within 40 m the game's wall test also finds walls; REACH 40 uses that test alone.

With WALL ZIPS off, the marker shows only when a web can go to it: Spider-Man in the air and the point at least MINIMUM HEIGHT above Spider-Man.

## Webs

In the air, each web attaches at the marker. The game (or Definitive Swinging) still picks the hand and plays the swing; only the point changes. With no
marker showing, FALLBACK decides: no web, or the game's own point.

## Zips

The zip uses the game's own zip-to-point press, whatever it is bound to (Definitive Swinging moves it), on the ground and in the air. Spider-Man lands on
the surface facing it, so zips to walls at an angle and to far points stick.

## Known limits

- Zips go to surfaces the game itself would not zip to. A zip to a surface Spider-Man cannot hold (glass, a sign) may end in a fall.
- The game's own ledge zips still use the game's own ledges, wherever they are.
- With FALLBACK at NO FALLBACK, a web fired with no marker showing does nothing, by design.
- The mod is built around Peter Parker. Story sections played as other characters are untested.

## Compatibility

- **Definitive Swinging** (saltyb): made to run beside it; checked together.
- **Wall Slingshot** and other script mods that cast the same physics rays: when two scripts hook the ray function at the same moment, one can be cut out,
  and Aimed Webs then had no camera point (only the game's own targets). Loading Aimed Webs after them in Overstrike avoided it. Since 1.0.0 Aimed Webs
  notices this and chains its hook back in; the log then says "chained back in".
- Another script mod that hooks the swing point or the zip may leave a feature switched off; the log says which.

## How it works

| File | What |
|---|---|
| `src/marker.*` | Choosing the marker point, showing it, and the zip to it |
| `src/swing.*` | Webs in the air to the marker point |
| `src/settings.*`, `src/menu.*` | MODS > AIMED WEBS |

Rays come from the repository's shared `common/game/rays`. The game knowledge behind it is in [docs/internals](../docs/internals/README.md), mostly
[web moves and afterimages](../docs/internals/web-moves-and-afterimages.md).

For testing, lines written to `Documents\Marvel's Spider-Man Remastered\AimedWebs\command.txt` run commands (`find`, `mark <text>`, `state`); results go to the log.

## Build

`build.cmd` builds and packs `AimedWebs.script` and copies it to Overstrike's Mods Library.

## Credits

- The swing point hunter's layout and the mover's airborne flag are from **saltyb's Web Swing Controls** v0.4.4 (GPL-3.0). Thanks to saltyb, whose
  Definitive Swinging this mod was made to sit beside.
- The ray casting method is from **Ilya Mezerowsky's SpidyVR** (https://github.com/IlyaMez/SpidyVR, GPL-3.0). The menu tab uses the repository's shared
  `common/modmenu`, which follows the same author's method.
- MinHook by Tsuda Kageyu.

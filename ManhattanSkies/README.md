# Manhattan Skies

Time of day, sky, sun and fog control for Marvel's Spider-Man Remastered (Steam, `Spider-Man.exe` 4.0630.0.0 only). A native `.script` for Overstrike's script support. Part of the [MSMR-Modding](../README.md) repository; its `recon/` folder (game-derived catalogs, dumps, screenshots) is git-ignored and never committed.

## What it does
A **MANHATTAN SKIES** tab in the game's **pause menu > SETTINGS** (added by `../common/modmenu/`):

| Row | What it does |
|---|---|
| PRESET | Applies a look saved as an ini file in `Documents\Marvel's Spider-Man Remastered\ManhattanSkies\Presets\` (26 ship with the mod, built from the game's own skies; copy a file to share it). CUSTOM is the player's own unsaved settings (kept in `custom.ini`). A preset sets the rows it names and returns the rest to AUTO. |
| TIME OF DAY | The game's seven lighting modes, including Early Morning (the game's `kBlackout`) and the overcast looks its own option never offers. Applies at once without a loading screen (`seamless.cpp` skips the game's lighting-transition load screen). Remembered across launches and applied to the game's own load-time choice, so story missions use it too. |
| ATMOSPHERE | Per time of day: the game's own atmosphere or an atmosphere mod from `Documents\...\ManhattanSkies\Atmospheres\` (`.smpcmod`, `.modular`; up to 31 per time of day). Mods are added to the game's asset table at run time and read from a `cache` folder; nothing in the game's files is replaced. Needs at least one Overstrike mod that replaces game files (its archive is borrowed); without one the row reads NEEDS AN OVERSTRIKE MOD. Atmosphere mods keep their author's values; rows set by the player still apply. |
| DYNAMIC CYCLE | A full day on repeat (2 to 60 minutes): Early Morning, Day (one day in four overcast), Sunset, Night. The sun travels; each phase may bring a random sky and a random sun strength, fog density, fog distance and haze (base-game skies only). Each switch is one clean change; every phase runs its full length from when it actually starts; the cycle pauses with the game and resumes from the ini on the next launch. |
| CYCLE ATMOSPHERES | The cycle also picks among the installed atmosphere mods. An ATMOSPHERE picked by the player wins. |
| SKY STYLE / SKY VARIANT | Any of the game's **124 atmospheres** on top of the time of day (for example Day lighting under a Sunset sky). Table of every look: `docs/SKY_LOOKS.md`. |
| SUN DIRECTION, SUN HEIGHT, SUN COLOR, SUN COLOR AMOUNT, SUN BRIGHTNESS | Turn, raise, tint (fully or partly) and scale the sunlight; SUN BRIGHTNESS OFF removes direct sunlight. |
| AMBIENT LIGHT, AMBIENT COLOR | Experimental fill light that lifts the shadows independently of the sun. |
| FOG DENSITY, FOG DISTANCE, FOG COLOR, FOG COLOR AMOUNT, HAZE | Fog thickness, start distance, color, and the white distance veil. |
| EXPOSURE, COLOR FILTER, CLOUDS | Picture brightness in stops, a color tint over everything, and the cloud layer on or off. |

Y (reset all) resets the sky rows to AUTO; X resets one row. Settings are saved to `Documents\Marvel's Spider-Man Remastered\ManhattanSkies\ManhattanSkies.ini` and applied again when a world loads. "AUTO" always means the game's own value.

## Layout
- `src/`: source. `build.cmd` builds `build\ManhattanSkies.dll` and `.script`; it installs nothing into the game (the package goes to Overstrike's Mods Library). `log`, `memory`, `scan`, `gamethread`, `watchpoint` and the Settings tab (`modmenu`) come from the shared [`../common/`](../common/README.md).
  - `sky.cpp`: the settings, the look tables, the override logic (load an atmosphere, swap weights, swallow the game's own base activation, release it again), sun and fog edits.
  - `menu.cpp`: the tab's rows. `recorder.cpp`: hooks, slot access, dev tools. `looks_extra.inc`: generated look table.
  - `atmpacks.cpp`: reads the Atmospheres folder (`.smpcmod`, `.modular`) and unpacks textures to the cache. `toc.cpp`: adds those assets to the game's asset table and serves their reads from the cache files (a synchronous handle: RECON Part 28). `seamless.cpp`: skips the load screen of a lighting change. `presets.cpp`: the shipped presets.
- [`../docs/internals/atmosphere-and-menu-recon-log.md`](../docs/internals/atmosphere-and-menu-recon-log.md): what is known, with [V] verified / [I] inferred / [?] unknown tags (Parts 1-28).
- [`docs/SKY_LOOKS.md`](docs/SKY_LOOKS.md): every look, its label (an educated guess from the file name) and its real file.
- `recon/`: catalogs and logs copied out of the game. `tools/`: Python helpers (atmosphere catalog, label table, sweep).

## Dev control
Write a line to `<game>\scripts\ManhattanSkies.cmd`; results go to `<game>\scripts\ManhattanSkies.log`. `sky [n]` sets a lighting mode; `look <style> <variant>`, `sun <dir> <height> <color> <bright> [fog]` (indices), `skystate`, `skyreset`, `atm`, `atmlist`, `atmload`, `atmrelease`, `adj`, `slotaddr`, `peek`, `pokef`, `poke32`, `recompute`, `findq`, `snap`/`snapdiff`, `loadtrace`, `uitrace`, `wp`, `menu`, `mark`. `tools/sweep.sh` cycles every curated look.

## Install
Add `ManhattanSkies.script` (from the release, or `build\` after `build.cmd`, which also copies it into Overstrike's Mods Library) to Overstrike's mod list and press **Install mods**. Overstrike needs **Enable .script support** and **Add '-scripts' to commandline.txt** on.

## Status
1.0.1 (2026-12-21). Release notes: [`docs/releases/manhattan-skies-v1.0.1.md`](docs/releases/manhattan-skies-v1.0.1.md). Earlier: [1.0.0](docs/releases/manhattan-skies-v1.0.0.md).

## Known limits
- A sun color edit can leave tinted patches in cached lighting until the time of day is changed.
- Some atmospheres come from cutscenes and look odd or foggy in the open world. They are offered on purpose.
- Changing the time of day with the game's own option while this mod is installed is overridden by the mod's TIME OF DAY.
- Only the five open-world atmospheres (Day, Early Morning, Sunset, Night, Overcast) can be replaced from the Atmospheres folder; mods for other atmospheres are skipped and logged.

## Credits
The Settings-tab method is SpidyVR's (IlyaMezerowsky, https://github.com/IlyaMez/SpidyVR, GPL-3.0), via Endless Arena's re-implementation and `common/modmenu/`. The log/memory/scan/gamethread layers come from Endless Arena. ALERT (Tkachov, GPL-3.0) documents the asset formats used by the catalog tools.

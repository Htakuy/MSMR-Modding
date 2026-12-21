## Manhattan Skies 1.0.1

A fix for the ATMOSPHERE row never appearing.

> Back up your saves before you try any mod.

### Fixed

- **ATMOSPHERE row missing with atmosphere mods in the Atmospheres folder.** The mod unpacked atmosphere mods with a `libdeflate.dll` expected in the game folder, and not every install has one. Without it no atmosphere mod could be read, so the ATMOSPHERE and CYCLE ATMOSPHERES rows never showed up. The mod now unpacks them itself and needs no extra file.

### New

- **ATMOSPHERE reports a failure.** When mod files are in the Atmospheres folder but none could be loaded, MODS > MANHATTAN SKIES shows **ATMOSPHERE: FAILED: SEE THE LOG** instead of hiding the row. The reason is in `scripts\ManhattanSkies.log`, in the lines that start with `atmpacks:` or `toc:`.

### Requirements

Unchanged from 1.0.0: `Spider-Man.exe` version exactly 4.0630.0.0, Overstrike 1.8.1 with script support on, and (for the Atmospheres folder only) at least one mod that replaces game files installed through Overstrike.

### Files

SHA-256 of ManhattanSkies.script: 0a52ec45ecf750a72494347a50854e227c013cd1cee3f099f0a462304f210af4

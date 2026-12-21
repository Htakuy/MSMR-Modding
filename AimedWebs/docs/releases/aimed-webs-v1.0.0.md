## Aimed Webs 1.0.0

Webs and web zips that go where you aim, in Marvel's Spider-Man Remastered.

> Back up your saves before you try any mod.

### Marker

- A marker shows the point the camera is aimed at, on walls, roofs and ledges, up to 150 m away.
- Ledges and walls the game finds itself are used when they sit near the centre of the screen; off-centre ones are passed over, so the marker follows your aim.

### Webs

- In the air, every web attaches at the marker.
- With no marker showing, a web fires nothing, or the game's own point (FALLBACK).
- A minimum height can keep webs off low points.

### Zips

- The game's own zip-to-point press zips Spider-Man to the marker, near or far, and he sticks to the surface at any angle.
- Wall zips can be switched off; the marker then shows only where a web can go.

Everything is set in MODS > AIMED WEBS. Made to run beside saltyb's Definitive Swinging, and works without it.

### Known issues

- Zips go to surfaces the game itself would not zip to; a surface Spider-Man cannot hold may drop him.
- The game's own ledge zips still go to the game's own ledges.
- A script mod that hooks the same game functions may leave a feature switched off; the log says which.

### Not tested

- The automatic recovery when another script's ray hook cuts Aimed Webs' out (loading Aimed Webs after Wall Slingshot is the tested workaround).
- WALL ZIPS switched off, and the marker hiding when nothing can use it.
- Keyboard and mouse.
- Controllers other than the DualSense, including Xbox controllers, the Steam Deck and a controller under Steam Input.
- Story sections played as characters other than Peter Parker.

### Requirements

- Marvel's Spider-Man Remastered, **`Spider-Man.exe` version exactly 4.0630.0.0**.
- Overstrike 1.8.1 with **Enable .script support** and **Add '-scripts' to commandline.txt** on.

### Credits

Swing point and mover layouts from saltyb's Web Swing Controls (GPL-3.0). Ray method from Ilya Mezerowsky's SpidyVR (GPL-3.0). MinHook by Tsuda Kageyu.

### Files

SHA-256 of AimedWebs.script: __SHA256__

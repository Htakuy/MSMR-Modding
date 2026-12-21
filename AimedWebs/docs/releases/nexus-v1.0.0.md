# Nexus text for 1.0.0

## Main page description

Description

Aimed Webs sends webs and web zips where the camera is aimed in Marvel's Spider-Man Remastered. A marker shows the point the camera is aimed at, on walls, roofs and ledges up to 150 m away; webs in the air attach there, and the zip-to-point press zips Spider-Man there, landing on the surface at any angle.

It is made to run beside saltyb's Definitive Swinging, which keeps the triggers, the web hold and the hand animations while Aimed Webs chooses where the webs go. It also works on its own.

Aimed Webs reads no buttons itself: the zip uses the game's own zip-to-point press, whatever it is bound to.


Installation instructions

1. Back up your saves.
2. In Overstrike's settings for the game, turn on "Enable .script support" and "Add '-scripts' to commandline.txt".
3. Add "AimedWebs.script" to Overstrike and enable it. When updating, remove the old version first.
4. Press "Install mods".
5. Set it up in the pause menu under MODS > AIMED WEBS.

To uninstall, untick the mod in Overstrike and press "Install mods" again.


Main features

Marker
- A marker at the point the camera is aimed at, up to 150 m away.
- Ledges, walls and perches the game finds itself are used when they sit near the centre of the screen; off-centre ones are passed over, so the marker follows the aim.

Webs
- In the air, every web attaches at the marker.
- With no marker showing, a web fires nothing, or takes the game's own point (FALLBACK).
- A minimum height keeps webs off points that are too low.

Zips
- The game's zip-to-point press zips Spider-Man to the marker, near or far, and Spider-Man sticks to the surface at any angle.
- Wall zips can be switched off; the marker then shows only where a web can go.

Settings (MODS > AIMED WEBS)
- AIMING: the marker, webs and zips on or off.
- WALL ZIPS: zips to the marker on or off.
- REACH: 40, 60, 100 or 150 m.
- FALLBACK: NO FALLBACK or GAME, for a web with no marker showing.
- MINIMUM HEIGHT: ANY, or 1, 3 or 6 m above Spider-Man.


Requirements

- Marvel's Spider-Man Remastered on PC, version 4.0630.0.0.
- Overstrike (made with version 1.8.1) with .script support on.
- Recommended: Definitive Swinging by saltyb.


Compatibility

- Definitive Swinging: made to run beside it, and tested together.
- Wall Slingshot and other script mods that cast rays the same way: if Aimed Webs' marker only ever lands on nearby walls, load Aimed Webs below them in Overstrike. Aimed Webs also tries to recover from this by itself.
- A script mod that hooks the same game functions may leave a feature switched off; the log (scripts\AimedWebs.log in the game folder) says which.


Shout outs

- saltyb, for Definitive Swinging, and for Web Swing Controls (GPL-3.0), whose swing point and mover layouts Aimed Webs uses.
- Ilya Mezerowsky, for SpidyVR (GPL-3.0), whose ray casting method Aimed Webs uses, and whose menu method the MODS menu follows.
- Tkachov, for Overstrike and its .script support.
- Tsuda Kageyu, for MinHook.

Source code (GPL-3.0): https://github.com/Masacaai/MSMR-Modding/tree/main/AimedWebs

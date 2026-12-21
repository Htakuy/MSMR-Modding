# modmenu (the shared MODS menu library)

Adds a **MODS** entry under **SETTINGS** in the pause menu. It opens the game's options screen with one tab per installed script mod; SETTINGS keeps only the game's own tabs. The title screen has no MODS entry. A script built with the earlier version of this library, if it starts first, still puts every tab into Settings.
Every mod compiles `modmenu.cpp` into its own DLL. The first mod to start becomes the host (it hooks the game's menu functions once and
builds every tab); the others find it through a named shared object (`Local\MSMR_ModMenu_v1_<pid>`) and hand over their rows and callbacks,
so load order does not matter.

API: see [modmenu.h](modmenu.h) (`Register`, `KeepMenuOpen`, `TraceUi`, `LogStatus`). Used by [Endless Arena](../../EndlessArena/README.md)
and [Manhattan Skies](../../ManhattanSkies/README.md). How it works and which addresses it uses: [atmosphere-and-menu-recon-log.md](../../docs/internals/atmosphere-and-menu-recon-log.md) Parts 6-9 and [ui.md](../../docs/internals/ui.md).
It is an internal library for these mods, not a public base for other mods (see [ROADMAP](../../docs/ROADMAP.md), "ModSettings").

Method: SpidyVR (IlyaMezerowsky, GPL-3.0, https://github.com/IlyaMez/SpidyVR) found how to add a tab and a first-page button to the game's
Settings; see [../THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md).

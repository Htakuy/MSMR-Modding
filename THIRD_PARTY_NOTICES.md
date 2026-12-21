# Third-party notices

The built `EndlessArena.dll` statically links the libraries below. Their licenses require these notices to travel with
binaries; they apply to those libraries only. The rest of this repository is under the GNU GPL v3 (see `LICENSE`).

## MinHook (and the bundled HDE disassembler)

Fetched by vcpkg at build time (`EndlessArena/vcpkg.json`). License text as shipped by the vcpkg port:

```
MinHook - The Minimalistic API Hooking Library for x64/x86
Copyright (C) 2009-2017 Tsuda Kageyu.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

================================================================================
Portions of this software are Copyright (c) 2008-2009, Vyacheslav Patkov.
================================================================================
Hacker Disassembler Engine 32 C
Copyright (c) 2008-2009, Vyacheslav Patkov.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE REGENTS OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

-------------------------------------------------------------------------------
Hacker Disassembler Engine 64 C
Copyright (c) 2008-2009, Vyacheslav Patkov.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

 1. Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
 2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE REGENTS OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Referenced, not included

Overstrike and ALERT (Tkachov, GPLv3), the MSMR Script SDK (Tkachov, GPLv3), Script Hook for MSMR and the 4.0630 compatibility patch, and ArkWeb
were read as references. No code from them is copied into the mod; `tools/toctool` re-implements the toc/hash format documented by ALERT.
Game assets belong to their owners and are not distributed.

## SpidyVR (reference and method)

The ENDLESS ARENA tab (`EndlessArena/src/menu.cpp`, `settings.cpp`) and the shared code that adds it to the game's Settings (`common/modmenu/`: one tab per script mod, the game's own tab and first-page code) follow the method that
**Ilya Mezerowsky's SpidyVR** (https://github.com/IlyaMez/SpidyVR, GPL-3.0) documents and uses for its SPIDY VR tab: copy a
tab, a setting and a heading from the game's own menu config, build the tab with the game's own builder, append it to
the tabs handed to Flash, and answer for the new setting numbers by hooking the game's per-setting functions. The
addresses, structure layouts and hook prologues for Spider-Man.exe 4.0630.0.0 come from SpidyVR's `docs/REFERENCE.md` and
`src/game_menu.cpp`; the code here is written for this mod. Thank you for working it out and publishing it.

## nanodanc's QuantumBreak (idea)

Echoes of Time's Hyper-Sense slow motion (T / D-pad Right) writes the same three fields of the hero's time-scale component as **nanodanc's "QuantumBreak"** Script Hook mod.
That mod was read for which fields to write and how often; no code from it is copied. Thank you for the idea.

Fresh Perspectives moves the gameplay camera by the method SpidyVR documents and uses (`src/game_bridge.cpp`): the follow camera mover's commit, the
camera transform layout and the position setter, with their addresses for Spider-Man.exe 4.0630.0.0. The code in `FreshPerspectives/src` is written for
this mod, and its Settings tab uses `common/modmenu` (see above). The MinHook notice at the top of this file covers `FreshPerspectives.dll` too.

Wall-Running Unlocked (`WallRunningUnlocked/`) uses the same follow camera commit to hold the view as a downward wall run starts, and `common/modmenu`
for its Settings tab. The MinHook notice covers `WallRunningUnlocked.dll` too.

Aimed Webs (`AimedWebs/`) casts its rays through `common/game/rays`, which follows SpidyVR's `src/native_rays.cpp`: the physics query, the
copied native query and the hit records, with their addresses for Spider-Man.exe 4.0630.0.0. The code is written for this repository. The MinHook notice
covers `AimedWebs.dll` too.

## saltyb's Web Swing Controls (layouts)

Aimed Webs uses two structure layouts from **saltyb's Web Swing Controls** v0.4.4 (GPL-3.0): the swing point hunter's fields (origin, actor right, the
candidate bank and the selected record; `ManualWebRuntime.cpp`) and the hero mover's airborne flag reached through the mover manager's handle
(`MoverBinding.cpp`). The code in `AimedWebs/src` is written for this mod. Aimed Webs is made to run beside saltyb's Definitive Swinging; it contains
nothing from it. Thank you for publishing your work.

## ButtersTM's Actor Relative Camera (idea)
Fresh Perspectives' surface camera follows the idea of **ButtersTM's Actor Relative Camera** for Marvel's Spider-Man 2, whose file was looked at for an
early lead on where the game keeps the camera's reference. No code from it is copied. Thank you for the idea.


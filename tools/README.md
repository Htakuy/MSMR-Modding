# tools: reusable scripts and programs

Everything here works on a copy of the game you own; outputs that contain game data are git-ignored and never committed.
Python tools need Python 3.12 and, per tool, `pip install minidump pefile capstone numpy`. Third-party clones (`tools/ALERT`, from Tkachov/ALERT) are fetched locally, see
[GETTING_STARTED.md](../docs/GETTING_STARTED.md). Method and examples: [REVERSE_ENGINEERING.md](../docs/REVERSE_ENGINEERING.md).

| Folder | What |
|---|---|
| `sigtools/` | Reading the executable and crash dumps: `fx.py` (disassembly with names, RTTI, xrefs, reflection tables), `sigscan`, `rtti`, `xrefs`, dump/stack readers, hash tools. Header of each file says usage |
| `assets/` | The asset archive: `extract.py`, `deps.py` (writes `common/game/preload_deps.inc`), `archives.py`, `tocinfo.py`, `vanilla_vs_mod.py`, Wwise names, `winter_trees.py` (builds the Winter Trees `.stage` mod) |
| `sigtools/` (2026-11-29) | `makesig.py` (unique signatures; `natives` checks a natives table against any exe, `check` re-finds addresses after a patch, `emit` prints natives.cpp entries; `natives_sigs.txt` / `internals_sigs.txt` hold signatures for the 59 shared natives and 52 documented addresses), `namebank.py` (turns any CRC-32 / lower-case CRC-32 / Wwise FNV-1 / asset CRC-64 back into a name from every known source; `build` once, then `namebank.py <hash>`), `ddl2cpp.py` (C++ structs for any reflected type, offset-checked with static_asserts; compiles with MSVC) |
| `assets/` (2026-11-29) | `zonegraph.py` (one zone's script graph), `zonecensus.py` (every zone's script nodes to a TSV), `zonequery.py` (search that TSV by class, zone or text, or count), `levelinfo.py` (the level's zones, regions, checkpoints, missions with objectives, overlay load rules), `savedump.py` (all save sections, named keys), `savediff.py` (what changed between two saves), `ddlblob.py` (the binary DDL encoding in saves) |
| `toctool/` | C++ offline checker for asset paths against the `toc` (needs vcpkg zlib and lz4) |
| `memory/` | Diffing memory dumps taken by the mods' dev commands (`datadiff.py`, `pausediff.py`) |
| `roster/` | Mines enemy actor files into Endless Arena's roster (`gen_roster.py` writes `EndlessArena/src/roster_data.inc`) |
| `runviewer/` | Browser viewer for the telemetry JSON each Endless Arena run writes |
| `docs/` | Repository maintenance: `check_links.py`, `gen_internals_index.py`, `rewrite_links.py` (see [MAINTAINING_DOCS.md](../docs/MAINTAINING_DOCS.md)) |
| `wiki/` | `sync.py`: builds (and pushes) the generated GitHub Wiki |
| `github/` | `create_issues.ps1`: opens the drafted issues of `EndlessArena/docs/issues/` |

Mod-specific scripts that only make sense for one mod's data stay in that mod's `tools/` (for example `ManhattanSkies/tools/`: atmosphere catalogs and look tables).

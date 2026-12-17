# Research: an editor and player pair on CDDA's engine

Status: research for the sqgame plan, 2026-12-17. It adds to
[sqgame.md](sqgame.md), which looked at CDDA's engine, map editing and
tile map editors. This document looks at what Jesse's vision of
2026-12-17 needs: an EasyRPG-style editor and player, with vanilla CDDA
as the first proof.

Sources read (all as data, nothing run):

| Source | Version read | Licence |
| --- | --- | --- |
| EasyRPG Player (github.com/EasyRPG/Player) | 79bf7b0, 2026-12-15 | GPL-3.0 |
| EasyRPG Editor (github.com/EasyRPG/Editor) | 520e797, 2026-11-08 | GPL-3.0 or later |
| liblcf (github.com/EasyRPG/liblcf) | 98460e4, 2026-12-15 | MIT |
| easyrpg.org/player and easyrpg.org/editor | read 2026-12-17 | |
| Cataclysm-DDA (github.com/CleverRaven/Cataclysm-DDA) | 741d5c4, 2026-12-17 (no `data/mods` content) | CC BY-SA 3.0 |
| Endless Sky (github.com/endless-sky/endless-sky) | 5ce50d2, 2026-12-16 | see section 5 |

Not read: the EasyRPG community forum threads and the R48 editor, both
found by search; reddit and Stack Overflow, which the network setting
does not allow. What users say about EasyRPG is therefore thin here.

## Summary

- EasyRPG and RPG Maker split the work three ways: a **player** that runs
  games, an **editor** that never links the player, and a **format
  library** both use (liblcf, MIT). The format is the seam, not the code.
- Their "debug" is a **mode of the same player**, started by the editor
  with arguments (`TestPlay`, `BattleTest`, a start map and position), not
  a second build. Jesse's vision asks for both: a debug build in the
  editor and an optimized build in the player. CDDA's build already has
  both (`RELEASE=0` at `-Og`, `RELEASE=1` at `-O2`/`-O3` with LTO).
- CDDA already keeps its game in data: vanilla CDDA is the engine plus a
  `core` content set in `data/json`, and mods are folders with
  `modinfo.json`. Effect-on-condition JSON (EOCs) moves many mechanics into
  data. "Change mechanics" in the editor is mostly editing JSON; changing
  the rules the C++ holds is a code change.
- Running **vanilla CDDA** means porting the whole engine, about 640,000
  lines in `src/`, not the 17,700-line core the first research proposed to
  rewrite. The port replaces CDDA's platform layer (SDL tiles and curses,
  about 15,700 lines) with squared, and keeps the rest.
- CDDA ships a debug menu of 107 actions in 7 groups and an in-game map
  editor. These are the "complete control" an editor needs, already
  written; the editor's job is to reach them from sqIDE.
- Endless Sky's code and data text are GPL-3.0 or later, its images mostly
  CC BY-SA 4.0. A fan game mixing its data with CDDA's (CC BY-SA 3.0)
  most likely has to be released under GPLv3. Fallout is a commercial
  game: this plan covers engine features for total conversions, not
  Fallout content.

## 1. The EasyRPG and RPG Maker model

### 1.1 Three parts

| Part | What it is | Language, UI | Licence |
| --- | --- | --- | --- |
| Player | Runs RPG Maker 2000 and 2003 games "as the original game interpreter (RPG_RT) does" (easyrpg.org/player) | C++, SDL, many platforms including Android | GPL-3.0 |
| Editor | Makes games; its main goal is to "import RPG Maker 2000/2003 games" (easyrpg.org/editor). Still in development, no release | C++23, Qt 6 and QML | GPL-3.0 or later |
| liblcf | Reads and writes the LCF game files (database, maps, map tree, saves) and an XML form of them | C++ | MIT |

The player and the editor share no engine code. Both read and write the
same files through liblcf. That keeps the editor small and lets the player
stay the one authority on how a game runs.

### 1.2 Test play

The player takes RPG Maker's own command-line arguments so that an editor
can start it (`src/player.cpp`, around lines 480 to 540 and the help text
near 1619):

- `TestPlay` or `--test-play`: debug mode. Sets `Player::debug_flag`, which
  opens a debug scene (switches, variables, teleport) and lets the player
  walk through walls while a debug key is held.
- `BattleTest N` or `--battle-test N`: start straight into a battle with
  troop N.
- `--start-map-id N`, `--start-position X Y`, `--start-party ...`: start on
  a given map, at a given tile, with a given party.
- `HideTitle` or `--hide-title`: skip the title screen.

The editor has the matching actions: Run game, Run here (current map and
tile) and Battle test (`src/core.cpp`, around lines 660 to 680), which open
a dialog that gathers the mode, map, position and party
(`src/ui/other/run_game_dialog.cpp`). The editor's source at this version
has no code that starts the player process yet, so that part is unfinished
there.

### 1.3 What sqgame takes from it

1. The editor and the player are separate programs. The editor starts the
   game; it does not contain it.
2. A shared format library is the seam. For sqgame that is CDDA's JSON and
   mod layout, read and written by a small library that sqIDE's editor
   screens and the engine both use.
3. "Run here": start the game on the map and tile being edited, with a
   chosen character. RPG Maker users rely on this most (Run and Run here
   are the editor's first two actions).
4. Debug is something the editor turns on, by flag, in the game it starts.

## 2. CDDA's engine and its content

### 2.1 Vanilla CDDA is content on an engine

- The game's content is JSON in `data/json`, loaded as a content set marked
  `"core": true` ("Used for DDA"). Every other content set is a mod.
- Mods are folders with a `modinfo.json` holding a `MOD_INFO` object. CDDA
  looks for them in `data/mods` (shipped), `./mods` and `USER_DIR/mods`
  (`doc/MODDING.md`, "Creating a barebones mod").
- JSON loads breadth-first through the folder tree, so a file is always
  read before the files in its subfolders
  (`doc/JSON/JSON_LOADING_ORDER.md`). Objects inherit with `copy-from` and
  change with `extend` and `delete` (`doc/JSON/JSON_INHERITANCE.md`).
- Effect-on-condition objects (EOCs, `doc/EFFECT_ON_CONDITION.md`, 6,179
  lines) express events, conditions and effects in JSON. A large share of
  what other games keep in code, CDDA keeps here.
- Game-wide switches a mod can set are "external options"
  (`data/core/external_options.json` in a full checkout).

So the vision's "add entities" (monsters, items, terrain, furniture,
professions) and much of "change mechanics" are JSON edits that CDDA
already loads without a rebuild. The limit is what the C++ decides:
the turn loop, map size and z-level range, how the map is drawn, and
behaviours named in JSON but written in C++ (for example item use
functions and C++ mapgen functions). The modding guide's table of
contents lists a section "That which cannot be modded", but the guide at
this version has no text under it, so the exact list is a question for
CDDA's sources, not a fact here.

### 2.2 The platform layer a port replaces

| File | Lines | Role |
| --- | --- | --- |
| `src/sdltiles.cpp` | 7,587 | SDL window, input, drawing for the tiles build |
| `src/cata_tiles.cpp` | 6,079 | Tileset drawing, the map in tiles |
| `src/wincurse.cpp` | 841 | Windows console |
| `src/ncurses_def.cpp` | 647 | curses terminal |
| `src/cursesport.cpp` | 559 | curses emulation the tiles build draws on |

Together about 15,700 of `src/`'s 639,482 lines (474 `.cpp` files). The
rest of the game draws through CDDA's curses-like window calls, so a
squared frontend that provides those calls and a tile view can carry the
whole game. This is the route of least change for running vanilla CDDA,
and the route the first research (sqgame.md, scope options) did not take:
it proposed rewriting a small core, which can never run vanilla CDDA.

### 2.3 Debug and optimized builds

CDDA's Makefile already has the two builds the vision names:

| Build | Flags | Use |
| --- | --- | --- |
| Debug (default, `RELEASE=0`) | `-Og` where the compiler has it, else `-O0`; symbols; optional `SANITIZE=address` and backtraces | Development; the editor's engine |
| Release (`RELEASE=1`) | `-O2` or `-O3` (`-Os` on some targets); optional `LTO=1` | Players |

Debug features are not limited to the debug build. Any build has:

- **The debug menu** (`src/debug_menu.cpp`, 5,101 lines): 107 actions in 7
  groups (Data 18, Game 18, Map 21, Overlays 16, Player 19, Spawn 11,
  Vehicle 4), each with search words, such as spawning items and monsters,
  teleporting, revealing the map and changing the character.
- **The map editor** (`src/editmap.cpp`, 1,731 lines): changes terrain,
  furniture, fields and traps on the live map, and applies mapgen.

For sqgame this means three things, not two:

1. The **player**: `RELEASE=1` with LTO under clang, debug menu reachable
   only when started in test play.
2. The **editor's engine**: the debug build, started by sqIDE in test play
   on the map being edited, with its debug menu actions and map editor
   exposed to sqIDE as commands.
3. The **editor screens** in sqIDE: maps, mods, sprites, entities, which
   read and write CDDA's files through the shared format library and do
   not link the engine.

### 2.4 Costs to measure

- CDDA's full build is large. Build time and binary size under clang and
  sqmake, on the phone and on a desktop, decide whether the debug engine
  can be rebuilt as part of an edit loop or only started.
- RAM: vanilla CDDA loads all of `data/json` at start. Squared's first
  priority is RAM, so the player's RAM with vanilla content is the number
  to record first.
- Exceptions: CDDA's JSON loading and error paths use C++ exceptions.
  squared is moving to `-fno-exceptions`. A ported engine in its own
  program can keep exceptions at first; whether it must drop them is a
  question for Jesse.

## 3. What "complete control" maps to

| Vision words | In CDDA today | Where it lives in sqgame |
| --- | --- | --- |
| Mod authoring | Mod folders, `modinfo.json`, load order | sqIDE: mod tree and JSON editing; the format library |
| Sprite drawing | Tileset folders, `tile_config.json`, sheets; the composer already ported to Lua | sqIDE: a sprite editor screen writing tileset sheets |
| Add entities | JSON objects with `copy-from` | sqIDE: entity forms over the JSON, validated by the engine |
| Change mechanics | EOCs and external options in JSON; C++ for the rest | sqIDE: JSON and EOC editing; C++ in sqIDE's code editor |
| Maps | Mapgen JSON; in-game editmap | sqIDE: the tile map editor screen (Dec 16 scope) |
| Debug | Debug menu, editmap, debug build | The debug engine, driven from sqIDE |

## 4. The first research, revisited

Still true from sqgame.md: the tile map editor screen, tilesets repacked for
phones, the licence line as a process line, play mode as its own program,
and mods as data. What changes:

- The proof of concept is vanilla CDDA, so the engine is ported whole
  rather than a free core rewritten.
- Scope option 3 ("CDDA content running on sqgame") becomes the first
  milestone rather than the last.
- The game screen Run opens is the debug engine, not a small new game.

## 5. Fan games: licences

Nothing in this section is legal advice; it is what the licence files say,
for Jesse to check.

### 5.1 Endless Sky

From its `copyright` file at 5ce50d2:

| Files | Licence |
| --- | --- |
| Code and data text (`Files: *`) | GPL-3.0 or later |
| Images | Mostly CC BY-SA 4.0 (161 entries); also CC0 (119), public domain (72), CC BY-SA 3.0 (19), CC BY 4.0 (6), CC BY 3.0 (5), Unsplash licence (2) |
| Sounds | Public domain (from freesound.org) |

- CDDA's content is CC BY-SA 3.0, whose adaptations may be shared under a
  later version (4.0). Creative Commons lists CC BY-SA 4.0 as one-way
  compatible with GPLv3. So a game that mixes Endless Sky's GPL data with
  CDDA's content most likely has to be released under GPLv3 as a whole.
- The two Unsplash-licensed images carry a restriction on selling unaltered
  copies; leaving them out is simplest.
- Endless Sky is real-time space trading and combat. CDDA's engine is
  turn-based on a ground tile map. A reimplementation needs ships, space
  travel and a different combat model, so it is more than a content change.
  That is a question for Jesse, not a finding against the idea.

### 5.2 Fallout

Fallout is a commercial game whose names, characters, art, maps and
writing belong to its owner. This research and the plan cover only engine
and editor features that any total conversion needs (new factions, item
sets, map sets, dialogue, a different setting). They do not plan Fallout
content, and none goes in these repos.

## Sources

- EasyRPG Player: `README.md`, `COPYING`, `src/player.cpp`.
- EasyRPG Editor: `README.md`, `COPYING`, `src/core.cpp`,
  `src/ui/other/run_game_dialog.cpp`.
- liblcf: `README.md`, `COPYING`.
- https://easyrpg.org/player and https://easyrpg.org/editor, read
  2026-12-17.
- CDDA: `Makefile`, `CMakeLists.txt`, `LICENSE.txt`, `doc/MODDING.md`,
  `doc/JSON/JSON_LOADING_ORDER.md`, `doc/JSON/JSON_INHERITANCE.md`,
  `doc/EFFECT_ON_CONDITION.md`, `src/debug_menu.cpp`, `src/editmap.cpp`,
  the platform files listed in 2.2.
- Endless Sky: `copyright`.

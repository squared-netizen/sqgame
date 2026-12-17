# Plan: sqgame, an editor and player on CDDA's engine

Status: **vision confirmed by Jesse, 2026-12-17.** The vision below is
cleaned up from Jesse's words of 2026-12-17; he confirmed it the same day
("your summary looks good"). The open questions at the end still decide
the sprints that wait on them. Process: squared `docs/guidelines/planning.md`.

Research: [../research/editor-player.md](../research/editor-player.md)
(EasyRPG's editor and player, CDDA's content and builds, fan game
licences) and [../research/sqgame.md](../research/sqgame.md) (CDDA's engine,
map editing, tile map editors). The plugin side rests on squared's
extension plan (squared `docs/plans/extensions.md`).

## Vision

Jesse's words, 2026-12-17:

> My vision is an EasyRPG style editor player setup. sqIDE with the sqgame
> plugin turns into the editor. while a dedicated player runs games on the
> engine. I want CDDA gameplay, the turn based maps, depth, etc.
>
> As proof of concept i want to get this setup to run vanilla CDDA. As a
> layered approach, where the raw engine in the editor is a debug build and
> the player is optimized for speed. The editor will allow complete control
> over every aspect of the engine, mod authoring, sprite drawing, etc. I
> also want users to be able to add entities and change mechanics.
>
> Part of my vision for sqgame is to take the cdda engine and re implement
> games that i love. like fallout, and endless sky. As fan fiction. Changes
> like that would require mostly content changes instead of actual rule
> changes since the engine mostly supports what would be needed and more.

Earlier scope, 2026-12-16: "the plugin should add a tile map editor screen
and some extra game specific commands to the code and gui editor. When the
run command is used another screen the game screen should launch."

Cleaned up (confirmed 2026-12-17):

> sqgame is an editor and a player for games built on CDDA's engine, set up
> the way EasyRPG and RPG Maker are.
>
> - **The editor** is sqIDE with the sqgame plugin. It runs a debug build of
>   the engine and gives complete control over it: maps, mods, sprites,
>   entities and game mechanics, plus game commands in the Code and GUI
>   editors and a tile map editor screen. Run opens the game screen on what
>   is being edited.
> - **The player** is a separate program that runs finished games on a build
>   of the engine made for speed.
> - **The gameplay** is CDDA's: turn-based, on tile maps with z-levels and
>   depth.
> - **The proof of concept** is this setup running vanilla CDDA.
> - **Later**, the same engine runs fan reimplementations of games Jesse
>   loves, such as Endless Sky, made mostly by changing content rather than
>   rules.

## End goal

### Must (the proof of concept)

- **The engine ported whole.** CDDA's `src/` builds under clang and sqmake
  as sqgame's engine. CDDA's platform layer (SDL tiles and curses, about
  15,700 lines) is replaced by a squared frontend; the rest of the game is
  kept as it is.
- **The player.** A separate program, built optimized (`-O3`, LTO), that
  runs vanilla CDDA from its own `data/json` on the phone: title, new
  character, play, save, load.
- **The editor's engine.** The same engine built for debugging (`-Og`,
  symbols, sanitizers on request), started by sqIDE in test play.
- **Run and Run here** in sqIDE: start the debug engine on the current map
  and tile, the way RPG Maker's editor starts its player.
- **CDDA's debug menu and map editor reachable from sqIDE.** Its 107 debug
  actions appear in sqIDE's Commands search while the game runs.
- **Mods as CDDA has them**: a folder with `modinfo.json`, CDDA's load
  order, `copy-from`, `extend`, `delete`. Vanilla CDDA is the `core` mod.
- **Touch.** The game playable with one hand on the phone through squared's
  input (one key, one act), with CDDA's keyboard commands still there for a
  keyboard.
- **RAM and frame time recorded** for vanilla CDDA on the phone, player and
  debug builds.

### Should (the editor)

- **The tile map editor screen** (Dec 16 scope): opens and saves CDDA
  mapgen JSON without reformatting it, draws it with CDDA tilesets, paints
  by symbol or id, undo, stamps, fills.
- **Mod authoring**: a mod tree, new mod from a template, load order shown,
  JSON checked against what the engine loads.
- **Entity forms**: monsters, items, terrain and furniture edited as forms
  over their JSON, with `copy-from` shown as inherited values.
- **Mechanics**: EOCs and external options edited in the Code editor, with
  completion and checks from game commands.
- **Sprite drawing**: a sprite editor screen that draws tiles and writes
  them into a tileset's sheets and `tile_config.json`.
- **Tilesets a phone can hold**: sheets repacked into pages of at most 2048
  or 4096 pixels, loaded on demand (UltiCa decodes to 87 MB today).
- **Game commands** in the Code and GUI editors (Dec 16 scope): new map,
  new mod, validate, run, run here, repack tileset.

### Could

- Hot reload of changed JSON into the running debug engine.
- Overmap and overmap specials in the editor; z-levels in the tile map
  editor.
- An iso tileset in the player.
- A packaging command that bundles a game (engine, mods, tileset) as a
  player install.
- A total-conversion template: a mod set that replaces `core` instead of
  adding to it.

### Extension options

- **Content (data layer)**: CDDA's own mods. Everything a game adds or
  changes, entities and mechanics included, is a mod.
- **Editor (plugin layer)**: the sqgame plugin registers screens (tile map,
  sprites, entity forms), commands and `plugin.sqgame.` settings through
  squared's extension facilities.
- **Engine scripting**: Lua 5.4 only for small, stable hooks in squared's
  shared sandbox, if EOCs are not enough. CDDA removed its Lua because its
  bindings broke constantly, so this waits for a second real use.
- **Engine code**: rule changes the data cannot express are C++ changes to
  sqgame's engine, edited in sqIDE's Code editor and rebuilt.

### The licence line

sqgame is under CDDA's licence, CC BY-SA 3.0 (Jesse agreed 2026-12-15).
The engine, in both its builds, is its own program. The editor screens in
sqIDE are written fresh and read CDDA's formats as data, so sqIDE keeps its
own licence; sqIDE starts the engine and talks to it, it does not link it.
This is the same line EasyRPG draws between its editor and player.

## Sprints

### Sprint 1: CDDA builds under squared's tools

CDDA's `src/` and its tests building with clang, libc++ and sqmake as a
desktop program, still with CDDA's own curses frontend, to separate build
problems from platform problems.

- Repos: sqgame, sqmake.
- Done when: CDDA's own test suite passes in the sqmake build; build time,
  binary size and RAM at the title screen are recorded for the debug and
  release builds.
- Waits on: question 2 (exceptions).

### Sprint 2: A squared frontend

Replace `sdltiles.cpp`, `cata_tiles.cpp` and the curses files with a squared
frontend: CDDA's window and text calls drawn with squared, the tile map
drawn with tilesets repacked for phones, input through squared's command
model.

- Repos: sqgame, squared (anything shared, such as atlas pages).
- Done when: vanilla CDDA starts, makes a character and plays on the
  desktop through the squared frontend.

### Sprint 3: Vanilla CDDA on the phone (the proof of concept)

The player build on Android: touch input, one-hand play, saves in the app's
storage, RAM within the phone's budget.

- Repos: sqgame, squared.
- Done when: on Jesse's phone, vanilla CDDA runs from title to a saved and
  reloaded game, with RAM and frame time recorded in this plan.
- Waits on: question 4 (which phone and its RAM).

### Sprint 4: The editor runs the game

The sqgame plugin in sqIDE: Run and Run here start the debug engine in test
play on the current map and tile; the debug menu's actions and map editor
show in sqIDE's Commands search; the game screen opens as its own tab.

- Repos: sqIDE, sqgame (the plugin cartridge), squared (the extension
  plan's sprints).
- Done when: from sqIDE, Run here starts the game on a chosen map tile and
  a debug action run from sqIDE (for example spawning an item) shows in
  the game.

### Sprint 5: The tile map editor screen

The Dec 16 screen, now reading and writing through the shared format
library: CDDA mapgen JSON, palettes, nested chunks, tilesets.

- Repos: sqIDE, sqgame.
- Done when: a CDDA house map opens, is edited and saves byte-identical
  outside the edit, and Run here opens it in the game.

### Sprint 6: Mods and entities

Mod tree, new mod, load order, entity forms with inheritance, EOC and
external option editing with checks from the engine.

- Repos: sqIDE, sqgame.
- Done when: a new mod made only in sqIDE adds a monster and an item, and
  both appear in the game started by Run.

### Sprint 7: Sprite drawing

A sprite editor screen for tileset sheets: draw, pick from the sheet, write
`tile_config.json`, repack.

- Repos: sqIDE, sqgame, sqgui (if its drawing tools are shared).
- Done when: a new sprite drawn on the phone shows for a new entity in the
  game.

## Tasks

- Replace the template placeholder in
  `cartridge/tree/sq_pkg/sqgame/sqgame.cppm` when Sprint 1 starts.
- Add CDDA's source to sqgame with where it came from (repository and
  commit) and its `LICENSE.txt`.
- Write the plugin cartridge (`plugin.sqgame`) with its commands and
  settings section.
- Record build times, binary sizes, RAM and frame times in this plan as
  each sprint measures them.
- Keep the first research's tileset work (the composer in Lua, the UltiCa
  measurements); Sprint 2 uses it.

## Questions for Jesse

1. **The editor and the engine:** the confirmed vision has the editor
   start the debug engine as its own program (EasyRPG's way), not inside
   sqIDE. Is that split right, or should any engine view live inside
   sqIDE?
2. **Exceptions:** CDDA's code uses C++ exceptions and squared is moving
   off them. Can the ported engine keep them while it is its own program,
   or must the port remove them?
3. **How closely to follow CDDA:** port one fixed CDDA commit and change it
   freely, or keep sqgame able to take CDDA's later changes? The second
   means keeping the platform layer as the only big change.
4. **The phone for the proof of concept:** which device and how much RAM?
   Vanilla CDDA loads all its JSON at start.
5. **Endless Sky:** its code and text are GPL-3.0 or later and its images
   mostly CC BY-SA 4.0, so a fan game mixing it with CDDA's content most
   likely has to be GPLv3 as a whole. It is also real-time space travel
   and combat, so it needs engine features (ships, space, real-time
   combat) beyond content. Is that still the second game, and is GPLv3
   for that game acceptable? (Not legal advice; worth checking.)
6. **Fallout:** it is a commercial game, so this plan covers only engine
   and editor features any total conversion needs (factions, item sets,
   map sets, dialogue, a new setting). Fallout's names, characters, art,
   maps and writing are not planned and do not go in these repos. Is that
   the right line?
7. **The first research's questions** (the map format, the default
   tileset, top-down or iso) still stand where they apply to Sprints 2 and
   5; see `../research/sqgame.md`.

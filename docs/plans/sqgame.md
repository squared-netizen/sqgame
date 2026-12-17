# Plan: sqgame, and its sqIDE plugin

Status: **draft, 2026-12-17.** The vision below is drafted from Jesse's
words and waits for him to confirm or correct it. Nothing in this plan is
built until it does. Process: squared `docs/guidelines/planning.md`.

Research: [../research/sqgame.md](../research/sqgame.md). The plugin side
rests on squared's extension plan (squared `docs/plans/extensions.md`).

## Vision (draft, for Jesse to confirm)

Jesse's words this draws on:

- 2026-12-17: "We started sqgame without a clear spec or end goal."
- 2026-12-15: the first plugin is "sqgame engine (which is just the
  underlying engine from the game cdda)". Asked about the licence: "i am ok
  with sqgame being under the same licence".
- 2026-12-16: "the plugin should add a tile map editor screen and some
  extra game specific commands to the code and gui editor. When the run
  command is used another screen the game screen should launch."

Drafted vision:

> sqgame is CDDA's engine made into a squared package: the parts of CDDA
> that make a tile world work (coordinates, time, ids and JSON data,
> field of view, pathfinding, maps and mapgen), rewritten where CDDA's
> code is tied to its game, and reading CDDA's own data formats. In sqIDE,
> the sqgame plugin adds a tile map editor that opens and saves CDDA map
> files and draws them with CDDA tilesets on the phone, game commands in
> the Code and GUI editors, and Run, which opens the game on the map being
> edited. The editor alone is useful to CDDA modders, who have no working
> map editor today.

## End goal

### Must

- Open, view and save CDDA JSON mapgen (24x24 and multiples, nested
  chunks), palettes resolved, saved without reformatting the file.
- Draw with CDDA tilesets: multitiles, `looks_like`, rotations, random
  variations, ASCII fallback; missing ids marked.
- Paint by meaning (a symbol or an id), the layer chosen for you.
- Touch: one finger paints, two pan and pinch, long press picks, the mode
  always visible, undo one tap away, stamps and fills.
- Run: the game as its own program, opened on the current map; saving in
  sqIDE reloads it.
- Tilesets repacked for phones: pages of at most 2048 or 4096 pixels,
  loaded on demand, under a RAM budget (UltiCa decodes to 87 MB today).

### Should

- Symbol view beside the tile view; an editable legend.
- Validation: undefined symbols, out-of-bounds coordinates, unknown ids.
- Stamps captured from the map; copy and paste with rotation.
- Iso tilesets in the game.
- Game commands in sqIDE: new map, validate, run, repack tileset.

### Could

- Overmap view, overmap specials, z-levels in the editor.
- Previewing random `place_nested` results by rolling them.
- Compressed (ETC2) sheets.
- Import and export of Tiled maps.

### Extension options

- **Mods as data**, CDDA's way: a folder with `modinfo.json`, loaded in
  order, `copy-from`, `extend`, `delete`.
- **Lua 5.4** only for small, stable surfaces (a mapgen function that
  returns rows, an event hook), in squared's shared sandbox. CDDA removed
  its Lua because its bindings broke constantly.
- **Plugin commands and settings** through squared's extension facilities
  (`plugin.sqgame.` keys).

### The licence line

sqgame is under CDDA's licence, CC BY-SA 3.0 (Jesse agreed 2026-12-15).
The game and engine run as their own program. The tile map editor screen
in sqIDE is written fresh and reads CDDA's formats as data, so sqIDE keeps
its own licence. See the research, section 4.3. This rests on question 3.

## Scope of the first release (proposed)

Option 1 of the research: the tile map editor in sqIDE first, then a game
that loads one map and lets you walk it with field of view. No monsters,
no items beyond showing them. Options 2 (a playable slice of CDDA's world)
and 3 (CDDA content running on sqgame) come after, if wanted.

## Sprints

### Sprint 1: Tilesets a phone can hold

A Lua repacker (the composer exists) from CDDA sheets to squared atlas
pages of at most 2048 pixels, and per-map sprite subsets. RAM measured for
UltiCa, Chibi_Ultica and Ultica_iso.

- Repos: sqgame.
- Waits on: question 5 (default tileset).

### Sprint 2: Read and write CDDA mapgen

A squared-side reader and writer for mapgen JSON: `rows`, `terrain`,
`furniture`, `fill_ter`, `palettes` with includes and override order,
nested chunks and `place_*` as markers. Saving keeps key order and CDDA's
JSON style. Tested by round-tripping every file in CDDA's `mapgen/house`.

- Repos: sqgame (format code, MIT-clean if it lives in sqIDE; see
  question 3), sqIDE.
- Waits on: questions 1 and 2.

### Sprint 3: The tile map editor screen

The screen, under squared's extension plan: a `tilemap` screen kind in
sqIDE configured by sqgame's plugin cartridge (or another answer to
question 7). Symbol and tile views, painting, stamps, fills, eyedropper by
long press, undo, validation.

- Repos: sqIDE, sqgame (the cartridge), squared (the extension plan's
  sprints 1 to 3).
- Done when: a CDDA house map opens, is edited and saves byte-identical
  outside the edit; drawing stays within the frame budget on the phone.

### Sprint 4: The free core

Port the closed core the research measured (49 units, about 17,700 lines):
coordinates, calendar, units, rng, ids, `generic_factory` on squared's data
loading, shadowcasting, simple pathfinding. Thin rewrites of the 18 units
it needs a few functions from (`json`, `debug`, `options`, `output`).

- Repos: sqgame.
- Done when: CDDA's own tests for those units pass under clang and
  sqmake, without exceptions where squared has moved off them.

### Sprint 5: Walk the map

A small map of terrain and furniture, a game screen with field of view and
movement, started by Run from sqIDE on the current map, reloaded on save.

- Repos: sqgame, sqIDE (Run action from the plugin).
- Waits on: questions 4 and 6.

## Tasks

- Replace the template placeholder in `cartridge/tree/sq_pkg/sqgame/sqgame.cppm`
  once Sprint 4 starts.
- Add the `sqgame` program answering `describe`, `call` and `health`.
- Write the plugin cartridge (`plugin.sqgame`) with its commands and
  settings section.
- Record tileset RAM and map frame times in this plan.

## Questions for Jesse

1. **What is sqgame for?** Making new CDDA-like games, editing CDDA's own
   content (maps for CDDA mods), or a general tile engine? This decides
   whether we keep CDDA's formats exactly or only borrow them.
2. **The map format:** read and write CDDA mapgen JSON as it is, or a
   squared format that CDDA maps are imported from?
3. **The licence line:** is the game a separate program under CC BY-SA
   while the editor lives in sqIDE under its own licence? The alternative
   puts CC BY-SA code inside sqIDE.
4. **The first game screen:** top-down only, or iso too (the 149 MB
   tileset)?
5. **Which tileset is the default**, and should a workspace carry all three
   (37 MB) or one?
6. **Is walking a map with field of view enough for the first Run**, or
   does it need monsters?
7. **The editor screen:** a screen kind sqIDE provides and the plugin
   configures (proposed), or a screen sqIDE opens for map files with no
   plugin hook?

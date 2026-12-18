# sqgame: the CDDA engine as a squared package, and the first sqIDE plugin

Date: 2026-12-17
Status: Research, for the plan. Nothing here is decided.

Later the same day Jesse set the vision as an EasyRPG-style editor and
player that runs vanilla CDDA first, and that evening he opened the
choice between rewriting the engine and porting CDDA's. Both change the
scope options below: see [editor-player.md](editor-player.md), section 4.

Scope set by Jesse: sqgame is "just the underlying engine from the game
cdda". The plugin "should add a tile map editor screen and some extra game
specific commands to the code and gui editor. When the run command is used
another screen the game screen should launch." sqgame is under CDDA's
licence, CC BY-SA 3.0.

How this was done: a sparse clone of CleverRaven/Cataclysm-DDA at
`741d5c4` (2026-12-17), with `src/`, `doc/`, `tests/` and a few data folders
checked out; an include graph of `src/` built with a short script (each
`#include "x.h"` between files in `src/`, a "unit" being `x.h` plus `x.cpp`);
a shallow clone of the newest CDDA map editor (Karto1000/CDDA-Map-Editor-v2)
to read; the local clones of sqgame, squared, squared-pg and sqIDE; web
pages for everything else. Line counts below are `wc -l`, measured here.
Nothing downloaded was built or run.

---

## Summary

1. **CDDA's code does not separate.** Every unit in `src/` reaches every
   other through includes: following the includes of `point` alone pulls in
   477 units, 520,847 lines, `game` among them. The hubs are what the
   earlier finding said, measured: `options.cpp` and `output.cpp` include
   `game.h` directly, `debug` reaches it through `input_context`, `json`
   through `output`, `calendar` through `display`. 149 of 474 `.cpp` files
   include `game.h` themselves, and `g->` is used 1,372 times in 143 files.

2. **A clean core can be cut out, and it is a little smaller than we
   thought.** Rewriting 18 units (33 files, 29,323 lines, but most of that is
   UI and options code we only need a few functions of) frees a closed core
   of 49 units, 65 files, 17,690 lines: points and coordinates, the calendar,
   units, rng, lines, overmap-scale A* (`simple_pathfinding`), flood fill,
   weighted lists, string and int ids, `generic_factory` (the JSON loader with
   copy-from), and shadowcasting (field of view). Correction to the Dec 16
   note: CDDA's main `pathfinding.cpp` is not generic, it includes `game.h`
   and `map.h`; and `lightmap.cpp` is map-bound too. Only `shadowcasting` and
   `simple_pathfinding` are free.

3. **The map, mapgen and the renderer cannot be taken; they must be
   rewritten.** `submap.h` alone pulls in 181 headers, `game.h` and `item.h`
   among them, because a submap tile holds a colony of `item`s and a
   `field`. `mapgen.cpp` (7,862 lines, 31 `jmapgen_*` piece types) includes
   `game.h` and writes straight into the live `map`. `cata_tiles.cpp` reads
   the player, `g` and the map in its draw call and is built on SDL.

4. **The formats are the asset, not the code.** CDDA's JSON mapgen (24x24
   `rows` of symbols, `terrain` and `furniture` keys, `palettes`, nested
   chunks), its tileset format (`tile_config.json`, multitiles, `looks_like`,
   ASCII fallback) and its 918 mapgen files and 117 palettes are what a
   sqgame map editor should read and write. Of 464 mapgen objects in
   `data/json/mapgen/house`, 460 use `palettes`, 459 `rows`, 446 `fill_ter`,
   155 `place_nested`; every other key is used by fewer than a third.

5. **Nobody has a working CDDA map editor today, and modders say so.**
   CDDA's own doc says "Third party map editors are currently out of date."
   The newest effort (Karto1000's, Rust and Tauri, pushed 2026-12-16) is a
   viewer only; its editor "has not been implemented". The in-game map editor
   edits the live map and cannot export mapgen. Modders' two loudest
   complaints: working the 24x24 grid by hand, and restarting the game to see
   a change.

6. **The tilesets are too big for a phone as they are.** Decoded to RGBA,
   UltiCa's sheets are 87 MB, Chibi_Ultica's 98 MB, Ultica_iso's 149 MB.
   UltiCa's `normal.png` is 512x14272, taller than the 2048 pixels GLES 3.0
   promises and the 4096 most phones give. sqgame has to repack (into pages
   of at most 2048 or 4096), load only the sprites a map uses, and probably
   compress (ETC2 is on every GLES 3.0 device).

7. **The plugin protocol cannot host a screen.** Today a plugin is a program
   on PATH asked `describe` and `call`: one JSON request, one JSON answer,
   shown as a note (`sqide/sq_app/src/ide/native_code.cpp:3124-3140`). A tile
   map editor screen and a game screen need more than that, and where they
   live decides the licence question.

8. **The licence boundary and the process boundary should be the same
   line.** CC BY-SA 3.0 makes "a work based upon the Work" share alike, and
   Creative Commons itself recommends against its licences for software. If
   sqgame's engine code is linked into sqIDE, the sqIDE binary carries CC
   BY-SA terms. Keep the engine in its own program (the game) and write the
   editor screen fresh, under MIT, reading the CDDA formats as data.

9. **Play mode should be a separate process.** Godot's maintainers kept the
   running game in its own process even when they embedded its window in
   the editor (4.4), for crash isolation and simplicity; Unity's in-process
   Play mode costs a domain reload or hand-reset statics. On Android, Godot's
   editor runs the game beside it in split screen. A separate sqgame APK (or
   activity) also keeps its RAM out of sqIDE's.

10. **sqgame today is a package skeleton plus three tilesets and a Lua
    tileset composer.** The C++ module is the template's placeholder
    (`cartridge/tree/sq_pkg/sqgame/sqgame.cppm:7-14`). There is no `sqgame`
    program for sqIDE to call and no plugin cartridge yet.

---

## 1. CDDA's engine

### 1.1 Size and shape

| What | Files | Lines |
|---|---|---|
| `src/*.h`, `src/*.cpp` (flat, no subfolders) | 493 + 474 | 639,482 |
| `src/third-party/` (fmt, imgui, flatbuffers, plf, zstd, ...) | | 154,400 |
| `tests/*.cpp` (Catch2) | 278 | 149,417 |
| `game.h`, `game.cpp`, `do_turn.cpp` | 3 | 14,013 |
| `map*.{h,cpp}` without `mapgen*` (map, mapdata, mapbuffer, map_memory...) | | ~25,300 |
| `mapgen*.{h,cpp}` | | 12,991 |
| `overmap*`, `omdata.h`, `overmapbuffer.*` | | 22,722 |
| tiles: `cata_tiles.*`, `sdltiles.*`, `tileset_loader.*`, `sdl_*`, `mod_tileset.*`, `tile_tint.*`, `pixel_minimap*` | | 22,325 |
| `editmap.{h,cpp}` (the debug map editor) | 2 | 1,911 |

Data: `data/json` holds 3,386 files, `data/json/mapgen` 918,
`data/json/mapgen_palettes` 117, `data/json/overmap` 113; `data/mods` has 48
entries (in-repo mods). There are 1,858 terrain and furniture ids in
`data/json/furniture_and_terrain`.

### 1.2 Coupling, measured

Most-included headers (number of files that include them): `type_id.h` 349,
`debug.h` 315, `point.h` 265, `coordinates.h` 251, `translations.h` 235,
`calendar.h` 224, `character.h` 204, `item.h` 197, `map.h` 181, `output.h`
178, `game.h` 153, `rng.h` 148.

Shortest include path from a basic unit to `game` (BFS over the graph):

```
point        -> debug -> input_context -> game
coordinates  -> debug -> input_context -> game
calendar     -> display -> game
units, rng   -> calendar -> display -> game
json         -> output -> game
options      -> game
output       -> game
cata_utility -> options -> game
generic_factory -> output -> game
shadowcasting   -> lightmap -> game
submap       -> basecamp -> game
mapdata      -> avatar -> game
mapgen       -> game
cata_tiles   -> game
```

So the Dec 16 finding holds: the hubs `debug`, `options`, `output`, `json`
are what drag everything in. A link that takes `point.cpp` takes the game.

What the project says about this. An external study (TU Delft, 2019) called
`game.cpp` a "mega-class", said "many classes in Cataclysm are
intertwined", that the Single Responsibility Principle is the most violated,
and that the big classes make "writing good tests virtually impossible"
(coverage then about 29%). CDDA's tests document warns that tests have
"been rendered flaky by ... interactions between tests via global objects
(often the player object)" (`doc/c++/TESTING.md`). The lead developer, when
Lua was removed: "dda is not a game engine, it is a game." The project is
deliberately single-threaded ("Improving Performance via Multithreading: Not
just no, but hell no", `doc/FREQUENTLY_MADE_SUGGESTIONS.md`), and notes that
field of view "is dominated by cache misses instead of computation".

### 1.3 What is in the free core

The include closure was cut by treating a set of units as "to be rewritten"
(we keep their interface and give it a new body). This set closes with no
leak:

**Keep (49 units, 65 files, 17,690 lines).** `point`, `coordinates`,
`coordinate_conversions`, `coords_fwd`, `map_scale_constants`,
`cuboid_rectangle`, `map_iterator`, `cube_direction`, `point_traits`,
`calendar` (1,755), `units`, `units_fwd`, `units_utility` (units total
1,695), `rng` (461), `line` (1,445), `simple_pathfinding` (661),
`weighted_list` (342), `flood_fill` (223), `mdarray`, `type_id`,
`string_id`, `int_id`, `generic_factory` (2,400), `value_ptr`, `colony`
(wraps plf::colony in third-party), `shadowcasting` (829),
`fragment_cloud`, `tileray`, `enum_traits`, `enum_conversions`,
`enum_bitset`, `flat_set`, `cata_bitset`, `cata_small_literal_vector`,
`cata_views`, `cata_type_traits`, `cata_assert`, `cata_unreachable`,
`cata_scope_helpers`, `cata_compiler_support`, `memory_fast`, `math_defines`,
`hash_utils`, `common_types`, `enums`, `list`, `demangle`, `json_error`,
`cached_options`.

**Rewrite (18 units, 33 files, 29,323 lines).** `debug` 2,322, `options`
5,029, `output` 4,306, `json` 4,109, `flexbuffer_json` 1,107, `display`
1,959, `cata_utility` 1,725, `color` 1,703, `init` 1,262, `omdata` 1,356,
`lightmap` 2,064, `catacharset` 853, `translation` 693, `translations` 253,
`wcwidth` 194, `game_constants` 200, `string_formatter` 102, `mod_tracker`
86. The line count overstates the work: the core uses a few functions of
each (`debugmsg`, a handful of options, string formatting, `JsonObject`
reads). For squared these map onto what exists: `sq.data` for JSON,
`std::format` for `string_formatter`, squared's error handling for `debug`,
`sq.settings` for the few options. `omdata` is only needed for
`om_direction`; `lightmap` only for `four_quadrants` and light constants in
its header.

**Not free, must be written new:** the map (`submap` keeps, per tile,
`ter_id`, `furn_id`, a light count, a `cata::colony<item>`, a `field` that
holds a `std::map`, a `trap_id` and radiation, `src/submap.h:62-72`), mapgen,
the renderer, the turn loop, the lightmap and the creature pathfinder.

Two notes for RAM:
- A CDDA submap tile, once a submap is not uniform, costs the colony and
  the field even when empty: dozens of bytes per tile, where a sqgame tile
  layer needs 2 bytes (a 16-bit id). CDDA does save memory with uniform
  submaps (one `uniform_ter` and no arrays, `submap.h:83-90`), which is worth
  copying.
- The per-z-level `level_cache` (`src/level_cache.h:31-104`) holds about 15
  arrays of 132x132 (floats, four-float quadrants, bools, bitsets). Summing
  the member types gives on the order of 1.5-2 MB per z-level, for 21
  possible levels. An estimate from the types, not a measurement of a run.

### 1.4 Coordinates and scales

From `doc/c++/POINTS_COORDINATES.md` and `src/map_scale_constants.h`:

- Axes: x right, y down, z up (negative is underground), z in
  [-10, 10] (`OVERMAP_DEPTH`, `OVERMAP_HEIGHT`, 21 layers).
- Scales: map square (ms); submap (sm) = 12x12 ms (`SEEX`); overmap terrain
  (omt) = 2x2 sm = 24x24 ms, the unit of mapgen; overmap (om) = 180x180 omt
  (`OMAPX`); segment (seg) = 32 for saves.
- Origins: `abs` (global), `bub` (the reality bubble, 11x11 submaps,
  132x132 tiles), `sm`, `omt`, `om`, `rel`, `veh`.
- Types are named `point_abs_ms`, `tripoint_bub_ms`, etc.: dimension, origin,
  scale. Conversion between scales and origins is explicit. This is a good
  design and is in the free core (`coordinates.h`, 1,470 lines with its
  `.cpp`). It fits squared's "no surprises": a wrong scale does not compile.

### 1.5 Mapgen

From `doc/JSON/MAPGEN.md` and `src/mapgen.cpp`:

- Every mapgen function builds a 24x24 area (one omt). Bigger buildings are
  several omts (`om_terrain` as a 2D array) or overmap specials.
- `"rows"`: usually 24 strings of 24 characters; each character is defined
  by `"terrain"` and `"furniture"` and other keys, directly or through
  `"palettes"`. A palette can include palettes; "the last palette listed
  overrides earlier ones, and definitions in the outer mapgen override
  anything in the palettes".
- `fill_ter`, `set` (point, line, square), `place_*` arrays with x/y (ranges
  allowed), `weight` to pick between variants, `rotation`,
  `predecessor_mapgen`.
- Nested mapgen: small chunks (1 to 24 wide) placed by `place_nested`,
  conditionally on neighbours, joins, flags or predecessors.
- Parameters: a value rolled once per scope (`overmap_special`, `omt`,
  `nest`, `omt_stack`) and reused.
- 31 piece types in `mapgen.cpp`: terrain, furniture, trap, field, item
  group, loot, monster, monster group, vehicle, npc, sign, graffiti, vending
  machine, toilet, gas pump, liquid, corpse, computer, sealed item, zone,
  variable, nested, remove_*, ter_furn_transform, make_rubble, faction,
  alternatively, constrained.
- The doc itself says JSON mapgen is "Not a programming language; no if
  statements or variables" (now partly untrue, with parameters) and that
  "Third party map editors are currently out of date."

What a viewer or editor must support first, by use in the house mapgens
(464 objects): `palettes` 460, `rows` 459, `fill_ter` 446, `terrain` 349,
`place_nested` 155, `furniture` 139, `place_loot` 127, `nested` 77,
`place_vehicles` 57, `items` 43, `place_monsters` 42. Sizes: 379 are 24x24,
74 are 48x24, 6 are 20x20 (nested).

### 1.6 Tilesets and the renderer

From `doc/TILESET.md` and `src/cata_tiles.cpp`:

- A tileset folder: `tile_config.json`, one PNG sheet per sprite size,
  `tileset.txt`, `layering.json`, `fallback.png`. Sources are one PNG per
  sprite, composed by `compose.py` (sqgame has a Lua rewrite).
- A tile entry: `id` (one or a list), `fg` and `bg` (sprite indexes, lists
  for rotations or weighted random variations), `rotates`, `multitile` with
  `additional_tiles` (`center`, `corner`, `edge`, `t_connection`,
  `end_piece`, `unconnected`, `broken`, `open`). Connections come from the
  terrain definitions (`connect_groups`, `connects_to`, `rotates_to`), not
  from the tileset. A full wall multitile is 16 variants.
- Variants by suffix: `_season_spring` etc., `_transparent` (for iso
  occlusion), gendered.
- `looks_like`: a missing id falls back to the sprite of the id it names,
  following a chain (`cata_tiles::find_tile_looks_like`,
  `cata_tiles.cpp:2401-2413`). Then the ASCII fallback: a glyph from
  `fallback.png` in the object's colour.
- `tile_info`: `width`, `height`, `pixelscale`, `iso`, `zlevel_height`.
- Draw order per tile (`cata_tiles.cpp:3583-4769`): terrain, furniture,
  trap, construction, graffiti, field or item, vehicle parts, critters,
  zone marks, highlights. Lighting levels choose tints.
- The renderer is SDL-based (`SDL_Texture`, `SDL_Rect` in `cata_tiles.h`),
  and `cata_tiles::draw` begins by checking `g` and the player
  (`cata_tiles.cpp:591-599`). Nothing of it moves; its data model and its
  order do.

Measured here, sqgame's composed tilesets:

| Tileset | On disk | Decoded RGBA, all sheets | Largest sheet |
|---|---|---|---|
| UltimateCataclysm | 7.7 MB | 87 MB | `normal.png` 512x14272 (29 MB) |
| Chibi_Ultica | 9.3 MB | 98 MB | 512x7968 |
| Ultica_iso | 20 MB | 149 MB | 3200x5520 |

UltiCa's `tile_config.json` has 9,318 tile entries. `fallback.png` alone is
512x8192 (17 MB decoded). GLES 3.0 only guarantees a `GL_MAX_TEXTURE_SIZE`
of 2048. squared's `TextureAtlas` reads libGDX text atlases with several
pages (`squared/graphics/texture_atlas.cppm`), so the natural path is: a
tool (Lua, beside `compose.lua`) repacks a CDDA tileset into pages of 2048
and an index; the game loads only the pages a map needs; ETC2, which "all
devices that support OpenGL ES 3.0" support, cuts RGBA8 by 4x (with alpha,
ETC2 RGBA8 is 8 bits per pixel against 32). The ASCII fallback can come
from squared's own font instead of a 17 MB sheet.

### 1.7 The turn loop and time

- 1 turn = 1 second (`time_duration` counts turns; `to_moves` is turns x
  100, `src/calendar.h:280-290`). Creatures act while they have moves.
- `game::do_turn()` (`src/do_turn.cpp:537`) advances `calendar::turn` by one,
  then processes weather, timed events, item wakeups, missions, NPCs and
  monsters, the player's input when they have moves, and more, all in one
  function on one thread.
- For sqgame this maps to squared's model on its own thread: the turn is a
  model tick; `time::DeadlineQueue` holds timed events (it never allocates,
  `squared/time/deadline_queue.cppm:17`); the screen reads the model's
  latest value through the Telegraph. CDDA's `calendar` (seasons, sunrise,
  moon) is in the free core.

### 1.8 Field of view, lighting, pathfinding

- Field of view: recursive shadowcasting per octant, templated over the
  arrays (`shadowcasting.{h,cpp}`, 829 lines), free. The light map that
  feeds it (`lightmap.cpp`, 1,932 lines) reads the map, vehicles, the
  weather and creatures, and is rewritten.
- Pathfinding: `pathfinding.cpp` (1,246) is `map::route` and includes
  `game.h`, `map.h`, `vehicle.h`. `simple_pathfinding` (661) is a generic
  A* on a grid used at overmap scale, free. A sqgame creature pathfinder can
  be written on the same pattern over sqgame's own map.

### 1.9 JSON loading and mods

- `generic_factory<T>` (2,400 lines with its header) loads objects by
  `"type"`, keeps string ids and int ids, and implements `copy-from`,
  `extend` and `delete` (`doc/JSON/JSON_INHERITANCE.md`: "it is possible for
  _some_ JSON `type`s to inherit ... inheritance is not always completely
  standard between `type`s").
- A mod is a folder with `modinfo.json` and JSON files; load order and
  dependencies are in `MOD_INFO` (`doc/MODDING.md`). CDDA ships 48 mods in
  the repo. Mods are data only: CDDA removed Lua. The fork Bright Nights
  added Lua back (Lua 5.3.6 with sol2, game bindings in `catalua_*` files).
- When DDA removed Lua, the reasons given were cost and design: the
  bindings were about 24,000 lines of C++ for about 2,000 lines of Lua, and
  "every change to any (internal!) game interface must be scrutinized for
  regressions". This is the warning for sqgame's own Lua: bind a small,
  stable surface, not the engine's internals.

---

## 2. CDDA map editing today

### 2.1 The in-game editor

`src/editmap.cpp` (1,731 lines), from the debug menu. It edits the live
game map: terrain, furniture, trap, field and radiation brushes; brush
shapes point, rectangle, filled rectangle, line, circle
(`editmap.cpp:1278-1290`); an item stack editor; "Generate new mapgen",
"Regenerate", "Rotate", "Apply" for an overmap terrain. It shows a tile's
details (move cost, light, visibility caches). It cannot write a mapgen
JSON (it writes only debug dumps such as `save/jtest-1j.txt`). CDDA's
testing doc describes it as for altering "small amounts of terrain". The
game can reload a tileset in play (`ACTION_RELOAD_TILESET`) but not mapgen.

### 2.2 External tools

| Tool | Tech | Does | State |
|---|---|---|---|
| CDDA-Map-Editor-v2 (Karto1000) | Rust + Tauri + React; 11,385 lines Rust, 4,731 TS | Views a mapgen, reloading on save; reads the game folder for palettes and nested; most non-iso tilesets | Active (pushed 2026-12-16); "the map editor has not been implemented"; no iso, no `rotates_to`, no mutable specials; licence CC BY 4.0 |
| Hostile Architect | Unity, itch.io | Paints a map with a "palette mixer", exports mapgen JSON to paste in; 48x and 96x maps; imports palettes | Monsters and vehicles "through code outside of the app"; 96x "will cause a fair amount of CPU strain"; does not read the game's files |
| Mapgen Explorer (achoum, 2018) | Java | Views prefabs with the tilesets; "Scan for Potential Errors" (undefined symbols, out of bounds) | Prototype; "wrong rotation, does not handle multiple png tileset"; stale |
| Cataclysm-DDA-Map-Editor (fork, 2016) | Java | Quick edits of JSON maps | Dead |
| cdda_maped (vetall812) | Python | Map editor | New, 0 stars |

No Tiled importer or exporter for CDDA mapgen turned up in a search.

### 2.3 What modders say

From the "Feature suggestion for a custom map editor" thread and the tool
threads on discourse.cataclysmdda.org:

- "the single most painful thing about making maps is actually generating
  and working with that 24x24 grid."
- "pretty annoying that you have to restart the game when you make changes
  to a map."
- Wanted: tabs, import and export, sizes over 24x24, custom tilesets,
  search, separate terrain and furniture layers, a list of tiles used,
  palette support, z-levels, copy and paste, notes on tiles.
- "I personally don't really want to create maps using just the tile view."
  and "I want to look at what symbols I've laid down and know what items
  might spawn on that tile." So: show symbols and the rendered view, both.
- "the potential for feature creep is huge"; "make a minimum viable product
  and let the community play around with it".
- "it seems that most of these Projects have been abandoned"; one author
  stopped because "the styling of the UI got too difficult and tedious".
- "Making a abstraction for the JSON format is pretty difficult."

What this means for us: the editor must edit the symbol grid and the
legend (palette) as first-class things, not only paint tiles; it must
round-trip JSON without wrecking its formatting; and a play view that
reloads on save is the single biggest win over the game itself.

---

## 3. Tile map editors in general

### 3.1 Tiled (mapeditor/tiled)

How it works. Tile layers, object layers, image layers, groups. Tools:
Stamp Brush (B) paints a tile or a multi-tile "stamp"; right-drag captures a
stamp from the map; Terrain Brush (T); Bucket Fill (F) "fills empty areas or
areas covered with the same tiles"; Shape Fill (P) rectangles and ellipses;
Eraser (E, Shift erases all layers); Rectangular Select, Magic Wand, Select
Same Tile; Random Mode (weighted by tile probability); Terrain Fill Mode.
Stamps are saved to slots (Ctrl+1-9) or by name with variations. Terrain
sets: corner, edge (16 tiles for two terrains each) and mixed (256, or the
47-tile blob); with rotation "a mere 15 tiles" can stand in for the 47.
Automapping: rule maps with `input_*` and `output_*` layers, listed in
`rules.txt`; "Every contiguous region of tiles on the input and output
layers is a rule." Custom properties on everything, plus custom classes and
enums. Extensions in JavaScript, from a system or project `extensions`
folder, reloaded without restart; project extensions are off by default for
projects you did not make.

What users say. "It can do more", copy and paste across layers with flips
and rotations, strong automapping and docs; but "uglier, and feels
clumsier", and "autotiling is a mess". Its author wants a Tiled for Android
but said "it will be a while"; an early Qt Quick viewer existed on a branch.

Take: stamps captured from the map; bucket and shape fills; select same
tile; custom properties; extension scripts reloaded live; asking before
running a project's scripts. Avoid: automapping's rule maps as a first
feature (powerful, hard to read, order-dependent: rules "match
simultaneously by default").

### 3.2 LDtk (deepnight/ldtk)

How it works. IntGrid layers hold values (walls, water); auto-layers paint
tiles from rules over an IntGrid ("Rules are grid patterns that will decide
if a specific tile should be painted"), in rule groups; entities with typed
fields; a world view of levels (grid-vania, linear, free); one documented
JSON file.

What users say. It "just works out of the box"; project-wide changes
propagate. But: no copy and paste across layers with flips; "Create,
resize, and select share the same mouse button", so "many times I create an
entity when I only wanted to move the existing one"; no iso; thin docs; a
review called the project "abandoned" at the time.

Take: the split between meaning and look. CDDA already has it: the
symbol grid with its legend is the IntGrid, and the tileset's multitiles
and `connects_to` are the auto-layer. Paint meanings; let the tileset draw.
Avoid: one gesture doing create, move and select. On a phone this is the
first thing to get right.

### 3.3 Godot TileMap and TileSet editor

How it works (Godot 4). Paint, line, rect, bucket fill (contiguous or all
of one id), picker (picks a pattern or a tile), eraser mode on every tool,
select-move-copy; patterns from a selection in the tileset or the map; a
random scattering mode with a chance of no tile; terrains (match corners
and/or sides); several TileMapLayers. Invalid ids drawn with a texture
tinted per id so the bucket can find and replace them.

What users say. The Godot 4 rewrite cost a lot of trust: "working with
Tilemap and Tileset is very unergonomic in 4.x compared to 3.x", "the
learning curve is definitely much steeper", animated autotiles had to be
recut. The Better Terrain plugin exists because the built-in terrains have
"tricky behaviors", are "quite slow", and their runtime API "is difficult
to use".

Take: showing missing or invalid ids loudly (CDDA maps name ids a tileset
may not have; draw the ASCII fallback and mark it); the picker that picks a
whole pattern. Avoid: an autotile system the person has to configure;
CDDA's tilesets already carry their connections.

### 3.4 RPG Maker (MZ, and WITH on Switch)

How it works. A tile palette in tabs A to E; tools pencil, rectangle,
ellipse, flood fill, shadow pen; right click is the eyedropper; autotiles
from tab A whose borders "adjusted automatically depending on how the tiles
are placed" (Shift turns it off); upper layers stack two deep; layer choice
"Auto" picks the layer from the tile.

What users say. On Switch the reviewer found placing tiles easy, but the
console version "cries out for mouse and keyboard controls", with "menus
and sub-menus galore".

Take: "Auto" layer: the person never picks terrain vs furniture; the id
says which. Few tools. Avoid: deep menus on a small screen.

### 3.5 Touch and mobile

- Godot's Android editor: "touchscreen and multi-touch support"; long press
  for context menus; it still says a keyboard and mouse "would still give
  you a better experience" and phones may be "suboptimal"; the game runs in
  split screen beside the editor.
- NotTiled (Android first, TMX/JSON): "multi-finger drag/zoom, and radial
  tool menus".
- Pixel Studio (pixel art, Android): zoom and move "with gestures and
  joysticks", layers, a tiling brush mode, stylus support.

For a finger, from all of the above: one finger paints, two fingers pan
and pinch (never paint with two); a long press picks (the eyedropper,
RPG Maker's right click); an explicit mode for select vs paint, shown
always; undo always one tap away; a magnified loupe or an offset cursor
when painting single tiles, since a finger hides the tile under it; stamps
and fills over single-tile painting, because a fingertip is several tiles
wide at a useful zoom. squared already has `gui::TrackPad` and
`gui::Joystick` (`squared/gui/track_pad.cppm`, `joystick.cppm`), which the
GUI editor work uses; Jesse's Dec 16 complaint about the GUI editor's
"jumpy" pointer and missing tap/double-tap applies here too.

---

## 4. Play mode: "Run" launching the game screen

### 4.1 How others do it

- **Godot**: the game is a separate process. In 4.4 its window can be
  embedded in the editor's Game tab, but it stays a subprocess. Its lead
  developer on running it inside the editor: "Far more complexity in both
  implementation and maintenance", "you can very easily destabilize or crash
  your editing context", and Unity-style drawbacks "such as editor
  instability, harder to debug, lose changes you make while editing". On
  Android the run opens "in a split-screen view, allowing you to interact
  with it while retaining full control over the Godot Editor" (needs
  multi-window).
- **Unity**: Play mode runs in the editor process. "By default Unity
  reloads the domain on entering Play mode to reset the application state",
  which "negatively impacts iteration times"; turn it off and "you must then
  manually reset state in your code", since static fields "persist between
  Play mode runs".
- **Tiled**: no play mode at all; it hands maps to an engine. LDtk, the
  same.
- **CDDA modders**: their wish is the reverse direction, the game picking
  up an edited map without a restart (Karto's viewer reloads on save).

### 4.2 What fits squared and sqIDE

| | A Stage screen inside sqIDE | A separate program (sqgame's own APK or activity) |
|---|---|---|
| RAM | Tilesets and the map in sqIDE's heap, on top of nvim and the editors | Its own process; Android reclaims it alone |
| Crash | Takes sqIDE (and open buffers) down | sqIDE survives |
| Licence | sqIDE links CC BY-SA engine code: the binary is an adaptation | Engine stays in the CC BY-SA program; sqIDE stays MIT |
| Latency to start | Fastest | An activity start, plus loading; mitigated by keeping it alive |
| Fit with today's plugins | Needs a new in-process plugin ABI | Matches "plugins run as separate programs" |
| Android | One activity | Split screen or a second task; `am start` from sqIDE |

The separate program wins on three of the four priorities and on the
licence. The link back to the editor is a small message channel: sqIDE
tells the game "load this map file at this point" and "reload"; the game
tells sqIDE "the player is at omt x,y" or "this id has no sprite". That can
be the SDK tool protocol extended with a long-lived mode, or a socket
speaking the same JSON. Hot reload on save is what CDDA modders ask for.

### 4.3 The licence line

- CC BY-SA 3.0, section 1: an Adaptation is "a work based upon the Work, or
  upon the Work and other pre-existing works"; section 4(b): an Adaptation
  must be distributed under the same licence (or a later one with the same
  elements). A Collection (separate works put together unmodified) is not
  an Adaptation.
- Creative Commons: "We recommend against using Creative Commons licenses
  for software." CC BY-SA 4.0 is one-way compatible with GPLv3; 3.0 is not
  said to be.
- So: the sqgame engine (ported CDDA code) and the game program are CC
  BY-SA. sqIDE's tile map editor screen, written fresh, reading CDDA JSON
  and PNGs as data at run time, stays MIT. If it shares code with the game
  (say, a mapgen reader), that shared code should be written fresh and
  live in squared under MIT, used by both, never copied from CDDA. This is
  my reading, not legal advice; it is a question to settle before code
  moves.

---

## 5. sqgame today

Repo: `squared-netizen/sqgame`, four commits: `7c50863` initial,
`ff9cf77` "start from template.package", `acd5eaa` CC BY-SA 3.0, `3eecde8`
"the UltiCa tilesets, and CDDA's compose.py in Lua (#2)".

- `cartridge/SQ-INF/manifest.json:1-44`: kind `package`, id
  `package.sqgame`, licence `CC-BY-SA-3.0`, `provides: []`, runtime model
  `none`, requires framework `>=1.0.0 <2.0.0`.
- `cartridge/tree/sq_pkg/sqgame/sqgame.cppm:7-16`: `export module sqgame;`
  with only `name()` returning `"package.sqgame"` ("Replace with the
  package's own").
- `cartridge/tree/sq/build/package_sqgame.lua:6-9`: adds that one module to
  a workspace's build.
- `cartridge/tree/sq_app/assets/sqgame/tilesets/`: UltimateCataclysm (7.7
  MB), Ultica_iso (20 MB), Chibi_Ultica (9.3 MB), from CDDA-Tilesets at
  `967a92b`, with credits (`README.md`, `SOURCE`). They ship into every
  workspace made with the package: 37 MB in each APK unless trimmed.
- `tools/compose.lua` (679 lines): CDDA's `compose.py` in Lua 5.4, same
  sprite numbers and `tile_config.json` as compose.py; no palette mode.
  `tools/lib/png.lua` (768): PNG decode and encode with inflate and
  deflate in Lua. `tools/lib/json.lua` (227). `tools/tilesets.lua` (58):
  refreshes the three tilesets. `tools/test/png_test.lua` (52), run by
  `sqmake test` (`build.lua:10-12`).
- `LICENSE`: CC BY-SA 3.0, "the engine is taken apart from the game and
  rewritten as C++23 modules on the squared framework".
- No engine code yet, no `sqgame` program, no plugin cartridge.

What the plugin protocol offers today:

- squared: `Settings::import_plugin(path)`
  (`squared/settings/settings.cppm:421`) keeps a cartridge of kind `plugin`
  whose `consumers.squared.plugin` names a `program` on PATH and the `apps`
  it is for; keys under `plugin.<id>.` are the plugin's settings with their
  own section and Reset (`squared/docs/design/preferences.md`, "Plugins" and
  "Plugin cartridges", built 2026-12-16). The cartridge carries data (a
  game's tilesets); the program comes from Packages.
- sq.tool: `describe` (1 MiB, ten seconds) and `call` (64 MiB, two minutes):
  one JSON request on stdin, one JSON response on stdout, a fresh process
  each time (`squared/docs/programmer/tool.md`).
- sqIDE: `PluginCatalog::ask` asks each plugin `describe` on a thread
  (`sqide/sq_app/src/ide/plugins.cpp:100-132`); each command becomes an Ex
  command (`map.open` of sqgame is `:SqgameMapOpen`,
  `plugins.cpp:158`), arguments typed from the line (`plugins.cpp:180`);
  the run is `sq::tool::call` off the UI thread (`native_code.cpp:3108`) and
  its result is shown as a status and a note (`native_code.cpp:3124-3140`).
  Built 2026-12-17 (#182). The commands appear on the Code screen; not yet
  in the GUI editor.

What is missing for Jesse's scope: a way for a plugin to add a screen, a way
for Run to start a game, a long-lived channel between them, and commands in
the GUI editor. Per squared's extension policy, the screen hook should not
be built until there is a second use; the tile map editor can be the
first, but it can also simply be a screen sqIDE shows for a file type
(`.json` with `"type": "mapgen"`), which needs no hook at all.

---

## Scope options for sqgame's first release

### Option 1 (smallest): map viewer and editor in sqIDE, a walk-around game

- **sqIDE (MIT)**: a Map screen for CDDA mapgen JSON. Reads `rows`,
  `terrain`, `furniture`, `fill_ter`, `palettes` (with includes and
  override order), `nested` and `place_nested` as markers, other `place_*`
  as markers with their legend; draws with a CDDA tileset (non-iso first),
  with ASCII fallback; symbol view and tile view; paint by symbol, stamps,
  rectangle and bucket fill, eyedropper by long press, undo; writes the
  JSON back keeping its key order and the CDDA JSON style.
- **sqgame (CC BY-SA)**: the free core ported (coordinates, calendar, rng,
  ids, `generic_factory` on `sq.data`, shadowcasting); a small map of
  terrain and furniture (no items, no fields); a game screen that loads one
  mapgen or a few omts and lets you walk with field of view. Run from sqIDE
  starts it on the current map; save in sqIDE reloads it.
- **Tools**: a Lua repacker from CDDA sheets to squared atlas pages of 2048
  (or 4096), and per-map sprite subsets.
- Effort: large but bounded. A guide: Karto's viewer is ~11,400 lines of
  Rust plus ~4,700 of TypeScript; the free core port is ~17,700 lines to
  adapt plus thin rewrites of `json`, `debug`, `options`, `output`
  interfaces. Two or three sprints.
- RAM: the editor needs one atlas of the sprites in use (a house uses a few
  hundred sprites, a few MB) and the map (2 bytes a tile per layer). The
  game: same, plus FOV caches for one z-level (~1.5-2 MB at CDDA's size).
- Licence: clean split, as section 4.3.

### Option 2: a playable slice of CDDA's world

Option 1, plus: overmap terrain and specials (a town from CDDA's data),
submaps loaded and saved around the player, z-levels, monsters with simple
AI and pathfinding, items as data only (spawn and show, no crafting),
time of day and light. Effort: three to five more sprints; this is where
CDDA's coupling bites, since monsters, items and the map all need rewrites.
RAM: needs a budget per submap and uniform submaps. Licence: unchanged.

### Option 3 (largest): CDDA content running on sqgame

Load CDDA's own `data/json` and a mod list, enough of items, monsters,
vehicles and the player to play. This is a reimplementation of most of the
640,000 lines; CDDA's own maintainers say DDA "is a game", not an engine.
Not a first release.

Recommendation, for discussion: Option 1, with the tile map editor in sqIDE
first (it has value on its own, for CDDA modders too) and the walk-around
game second.

---

## Candidate end-goal features

### Must
- Open, view and save CDDA JSON mapgen (24x24 and multiples, nested chunks)
  with palettes resolved, round-trip without reformatting the file.
- Draw with CDDA tilesets: `tile_config.json`, multitiles with
  `connects_to`, `looks_like` chains, rotations, random variations, ASCII
  fallback; missing ids marked loudly.
- Paint by meaning (a symbol or an id), not by sprite: terrain and furniture
  chosen by id, the layer chosen automatically.
- Touch: one finger paints, two pan and pinch, long press picks, visible
  mode, undo one tap away, a loupe for single tiles, stamps and fills.
- Run: the game screen as its own program, opened on the current map, and
  reload on save.
- Tilesets repacked for phones: pages of at most 2048 or 4096, loaded on
  demand, under a RAM budget.

### Should
- Symbol view beside the tile view, and the legend editable (what a symbol
  means, from which palette).
- Validation like Mapgen Explorer's: undefined symbols, out-of-bounds
  coordinates, unknown ids.
- Stamps captured from the map; select same tile; copy and paste across
  layers with rotation.
- Iso tilesets (Ultica_iso) in the game screen.
- Game-specific commands as plugin commands: `:SqgameMapNew`,
  `:SqgameMapValidate`, `:SqgameRun`, `:SqgameTilesetRepack`.

### Could
- Overmap view and overmap specials; z-levels in the editor.
- Parameters and `place_nested` conditions previewed by rolling them.
- ETC2 sheets.
- A Tiled importer and exporter (Tiled has a JSON map format and JS
  extensions).

### Extension options
- **Mods as data**, CDDA's way: a folder with `modinfo.json`, loaded in
  order, `copy-from`, `extend`, `delete` through `generic_factory`. This
  costs nothing new and is what CDDA's community already knows.
- **Lua 5.4**, squared's language for people: small, stable surfaces only
  (a mapgen function that returns rows; an event hook), sandboxed as
  squared's other Lua is. DDA's experience (24,000 lines of bindings, every
  internal change a regression risk) and Bright Nights' (sol2 bindings,
  read-only tables) both say: bind little.
- **Plugin commands** through sq.tool, as now.
- **Settings** under `plugin.sqgame.` (already tested in squared's settings
  tests).

---

## Questions for Jesse

1. What is sqgame for: making new CDDA-like games, editing CDDA's own content
   (maps for CDDA mods), or a general roguelike/tile engine? This decides
   whether we keep CDDA's formats exactly (round-trip with the game) or only
   borrow them.
2. Should the tile map editor read and write CDDA mapgen JSON as it is, or
   a squared format that CDDA mapgen is imported from?
3. Is the game screen a separate program (its own APK or activity, CC BY-SA)
   while the editor screen lives in sqIDE (MIT)? The alternative puts CC
   BY-SA code inside sqIDE's binary.
4. First game screen: top-down only, or iso too? Iso is the 149 MB tileset.
5. Which tileset is the default, and should a workspace ship all three (37
   MB) or one?
6. Is "walk around a map with field of view" enough for the first Run, or
   does it need monsters?
7. Should the editor screen be a plugin-added screen (needs a screen hook in
   the plugin protocol) or a screen sqIDE opens for mapgen files (no hook)?

---

## Sources

CDDA source and docs (local clone of github.com/CleverRaven/Cataclysm-DDA at
741d5c4; paths are into that repository):
- https://github.com/CleverRaven/Cataclysm-DDA (`src/`, `tests/`, `LICENSE.txt`)
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/c++/POINTS_COORDINATES.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/JSON/MAPGEN.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/TILESET.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/MODDING.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/JSON/JSON_INHERITANCE.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/c++/TESTING.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/FREQUENTLY_MADE_SUGGESTIONS.md
- https://github.com/CleverRaven/Cataclysm-DDA/blob/master/doc/TESTING_YOUR_CHANGES.md
- https://github.com/I-am-Erk/CDDA-Tilesets (via sqgame's `SOURCE`)

On CDDA's architecture and Lua:
- https://se.ewi.tudelft.nl/desosa2019/chapters/cataclysm
- https://discourse.cataclysmdda.org/t/the-state-of-lua-in-dda/15291
- https://cataclysm-bn.pages.dev/mod/lua/explanation/lua_integration

CDDA map editing:
- https://discourse.cataclysmdda.org/t/feature-suggestion-for-a-custom-map-editor/29600
- https://discourse.cataclysmdda.org/t/hostile-architect-location-builder-tool-extra-locations-mod/26351
- https://discourse.cataclysmdda.org/t/mapgen-explorer/15347
- https://discourse.cataclysmdda.org/t/overmap-special-mapgen-viewer/29718
- https://github.com/Karto1000/CDDA-Map-Editor-v2 (cloned and read)
- https://github.com/achoum/cataclysm_dda_mapgen_explorer
- https://github.com/vetall812/cdda_maped
- https://github.com/xdy-forks/Cataclysm-DDA-Map-Editor

Tile map editors:
- https://doc.mapeditor.org/en/stable/manual/editing-tile-layers/
- https://doc.mapeditor.org/en/stable/manual/terrain/
- https://doc.mapeditor.org/en/stable/manual/automapping/
- https://doc.mapeditor.org/en/stable/manual/scripting/
- https://doc.mapeditor.org/en/stable/manual/custom-properties/
- https://discourse.mapeditor.org/t/tiled-for-android-or-at-least-partially/959
- https://axebps-redlib.hf.space/r/gamedev/comments/1l5vhrw/tiled_vs_ldtk (a reddit mirror)
- https://ldtk.io/
- https://ldtk.io/docs/general/auto-layers/
- https://caioraphael1.github.io/studies/Art/LDtk/LDtk-review.html
- https://godotengine.org/article/tiles-editor-progress-report-2
- https://forum.godotengine.org/t/what-went-wrong-with-godot-4-tilemaps/55583
- https://github.com/Portponky/better-terrain
- https://rpgmakerofficial.com/product/MZ_help-en/01_07_01.html
- https://www.godisageek.com/reviews/rpg-maker-with-review
- https://github.com/wandsmire/NotTiled
- https://play.google.com/store/apps/details?id=com.PixelStudio

Play mode:
- https://godotengine.org/article/android_godot_editor_play_store_beta_release/
- https://github.com/godotengine/godot-proposals/issues/7213
- https://docs.godotengine.org/en/stable/tutorials/editor/game_embedding.html
- https://docs.unity.com/en-us/engine/6000.3/manual/programming-environment/code-reload-serialization/code-reloading-editor/domain-reloading

Licence and graphics:
- https://creativecommons.org/licenses/by-sa/3.0/legalcode
- https://creativecommons.org/faq/
- https://registry.khronos.org/OpenGL-Refpages/es3.0/html/glGet.xhtml
- https://developer.android.com/guide/playcore/asset-delivery/texture-compression

squared system (local clones): `sqgame/`, `squared/docs/design/preferences.md`,
`squared/packages/package.squared-core/tree/squared/` (graphics, time,
settings, docs/programmer/tool.md, docs/developer/sdk-tools.md,
docs/developer/extension-policy.md, docs/developer/stage.md),
`sqide/sq_app/src/ide/plugins.{cppm,cpp}`, `sqide/sq_app/src/ide/native_code.cpp`,
`sqide/docs/design.md`.

Blocked or partial: GitHub's REST API for single repositories
(`api.github.com/repos/...`) was refused for this session (repository search
worked; repos were read by `git clone`). The Godot pages
`docs.godotengine.org/.../using_tilemaps.html`,
`docs.godotengine.org/.../using_the_android_editor.html` and the Features and
Limitations part of `game_embedding.html` came back cut off, and
`godotengine.org/article/android-editor-reaches-stable/` failed to load, so
Godot's tile tools are described from the progress report and Godot's
Android run from the beta article. `doc.mapeditor.org/en/stable/reference/scripting/`
came back empty (the manual page was used). discourse.cataclysmdda.org and a
reddit mirror loaded; reddit itself was not tried.

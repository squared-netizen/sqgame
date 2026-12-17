# Research: an editor and player, CDDA's systems, and a story engine

Status: research for the sqgame plan, 2026-12-17, revised the same
evening. It adds to [sqgame.md](sqgame.md), which looked at CDDA's engine,
map editing and tile map editors. Sections 1 to 3 look at Jesse's first
vision of 2026-12-17: an EasyRPG-style editor and player, with vanilla
CDDA as the first proof. Sections 4 to 6 follow his later words the same
day: a general engine with hard constraints, rewrite or port, space
exploration in the style of Aurora 4X, and Universe and Campaign
cartridges.

Sources read (all as data, nothing run):

| Source | Version read | Licence |
| --- | --- | --- |
| EasyRPG Player (github.com/EasyRPG/Player) | 79bf7b0, 2026-12-15 | GPL-3.0 |
| EasyRPG Editor (github.com/EasyRPG/Editor) | 520e797, 2026-11-08 | GPL-3.0 or later |
| liblcf (github.com/EasyRPG/liblcf) | 98460e4, 2026-12-15 | MIT |
| easyrpg.org/player and easyrpg.org/editor | read 2026-12-17 | |
| Cataclysm-DDA (github.com/CleverRaven/Cataclysm-DDA) | 741d5c4, 2026-12-17 (no `data/mods` content) | CC BY-SA 3.0 |
| Aurora 4X: the unofficial manual (erikevenson.github.io/aurora-manual) | read 2026-12-17 | not stated |
| Neverwinter Nights wiki, Hakpack page (nwn.fandom.com) | read 2026-12-17 | |
| Foundry VTT glossary (foundryvtt.com/article/glossary) | read 2026-12-17 | |
| Starfinder starship combat (aonsrd.com) | read 2026-12-17 | |
| Star Fleet Battles article (wikiwand.com, a Wikipedia mirror) | read 2026-12-17 | |

Not read: the EasyRPG community forum threads and the R48 editor, both
found by search; reddit and Stack Overflow, which the network setting
does not allow; Aurora 4X's own forum, and a reddit thread on Aurora 4X
through a mirror site, which was refused. Aurora 4X is closed source, so
its code was not read; section 5 rests on one unofficial manual, which
marks some of its own claims as unverified. What players say about
EasyRPG and Aurora 4X is therefore thin here.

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
- **Rewrite or port** (section 4): porting keeps 640,000 lines that break
  squared's rules (exceptions, globals) and hold CDDA's rules in C++;
  rewriting meets squared's rules and gives a general engine, but vanilla
  CDDA then needs a reader that re-creates the rules CDDA's C++ holds.
  CDDA splits into about twenty systems; the plan reviews each before code.
- **Tiled space** (section 5.6): Starfinder's starship combat and Star
  Fleet Battles both run ship combat on a hex map in turns, on one level.
- **Aurora 4X** (section 5) models a galaxy of star systems joined by jump
  points that survey finds, ships built from components, and colonies. Its
  time moves in player-chosen steps that stop on events, which maps well
  onto turns. Its SpaceMaster mode is the "complete control" console.
- **Setting and story** (section 6): tabletop tools split rules, setting
  and adventure; Foundry VTT splits system, world and modules; Neverwinter
  Nights splits hak paks from modules. RPG Maker and EasyRPG keep one
  project per game. A Universe and a Campaign cartridge follow the first
  group.
- Endless Sky is out: Jesse does not want its code. Fallout and films are
  for users' own cartridges; sqgame ships none of their content.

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

## 4. Rewrite or port

Jesse's later words: "more EasyRPG and less hard coded CDDA", "open to a
complete rewrite of the engine and content", and "if we rewrite it from
the ground we are going to have to go over every api, system and system
boundary."

### 4.1 CDDA's systems and their sizes

Rough line counts from CDDA's `src/` at 741d5c4, grouped by file name, so
the groups overlap a little. They show where the work is, not exact
boundaries.

| System | Files (by name) | Lines, about |
| --- | --- | --- |
| Ids, JSON loading, mods | `json*`, `generic_factory`, `init`, `mod_manager`, `string_id`, `int_id` | 9,800 |
| Coordinates | `coordinates`, `point`, `map_scale` | 3,900 |
| The tile map, fields, light | `map`, `submap`, `mapbuffer`, `lightmap`, `shadowcasting`, `field*` | 12,800 |
| The overmap | `overmap*`, `omdata` | 19,600 |
| Map generation | `mapgen*` | 13,000 |
| Time and weather | `calendar`, `weather*` | 4,100 |
| Creatures, characters, NPCs, monsters | `creature*`, `character*`, `avatar*`, `npc*`, `monster*`, `mon*` | 91,700 |
| Items | `item*`, `iuse*`, `itype` | 64,900 |
| Vehicles | `veh*`, `vpart*` | 29,400 |
| Combat | `melee`, `ranged`, `ballistics`, `projectile`, `explosion`, `damage` | 11,500 |
| Crafting, construction, activities | `craft*`, `recipe*`, `requirements`, `construction*`, `activity*` | 50,600 |
| EOCs, conditions, dialogue | `effect_on_condition`, `condition`, `talker*`, `dialogue*`, `math_parser*` | 17,100 |
| AI and pathfinding | `behavior*`, `npcmove`, `monmove`, `pathfinding` | 13,400 |
| UI and input | `ui*`, `input*`, `*_ui`, `*menu*`, `output` | 45,900 |
| Rendering | `sdltiles`, `cata_tiles`, `*curses*`, `sdl_*` | 21,500 |
| Saving | `savegame*`, `*serialize*` | 8,100 |
| Sound | `sounds`, `sdlsound` | 3,200 |
| Debug | `debug*`, `editmap` | 18,200 |
| The game loop | `game`, `do_turn`, `handle_action`, `action` | 18,800 |

The part of `data/json` in the clone read (furniture, terrain, mapgen,
palettes and the top-level files) holds 712 files, about 256,000 lines and
13,152 objects of 148 distinct types. The full content set is larger:
items and monsters were not in the clone.

### 4.2 What each path costs

**Port CDDA's engine.**

- Keeps all of 4.1. Vanilla CDDA runs early; the platform layer (about
  15,700 lines) is the only part replaced first.
- Breaks squared's rules until rewritten: CDDA throws C++ exceptions, uses
  global state (`get_map()`, `get_avatar()`, the `game` object), and is not
  built as named modules.
- Many rules live in C++, not data: the game loop alone is 18,800 lines.
  "More EasyRPG" means pulling each rule out over time.
- Space exploration has no home: CDDA has vehicles on a ground map, not
  star systems.
- Licence: CC BY-SA 3.0, CDDA's, stays.

**Rewrite the engine.**

- Every system is designed against squared's rules from the start, after
  its review: `-fno-exceptions`, sq.errors, RAM first, named modules.
- The engine holds the hard constraints (z-level tile map, fine-detail
  entities, turns) and takes rules from data, the EasyRPG way.
- Space is a planned system, not an addition.
- Content has to be written: the first game is our own. Running vanilla
  CDDA would need a reader for CDDA's JSON and re-creating the behaviour
  of its 148 or more types and of the rules its C++ holds. That is most of
  the port's size again, so it is a "Could", not the proof.
- Longest to something playable.
- Licence: no CDDA code or content, so Jesse can choose.

### 4.3 What the first research said

Still true from sqgame.md: the tile map editor screen, tilesets repacked
for phones, play mode as its own program, and content as data. Its free
core of about 17,700 lines was the first sketch of a rewrite; the review
sprint replaces that sketch with a note per system.

## 5. Space exploration: Aurora 4X

Aurora 4X is a free, closed-source space strategy game by Steve Walmsley,
written in C# since 2020 (Visual Basic 6 before), keeping its data in a
SQLite database. What follows is from the unofficial manual, sections 1.1,
2.3, 18.2 and 18.5; it marks some of its own claims as unverified.

### 5.1 What it models

- **Star systems joined by jump points**, found by survey ships. Systems
  are generated when first reached: one to four stars by spectral class,
  with planets, moons, asteroids and comets.
- **Bodies** with atmosphere, gravity, temperature and mineral deposits;
  minerals show only after a geological survey.
- **Colonies** that need supply and may take decades to become habitable;
  terraforming; population; industry and mining.
- **Research** across hundreds of technologies.
- **Ships built from components**: engines, armour, weapons, sensors, fuel,
  cargo, crew quarters. "A ship is an engineering project rather than a
  menu choice."
- **Combat** at the level of single weapon mounts, missiles and point
  defence; ground forces; fuel, maintenance and supply; diplomacy.

### 5.2 How time moves

The player picks a step from 5 seconds to 30 days. The game works through
the step in slices (5-second slices near combat) in a fixed order: weapons
recharge, movement, sensors, fire control, fire, point defence, damage,
status, production, population, events. Events stop time whatever the step:
a contact, a launch, ships under fire, arrival, construction or research
done, a survey done.

For sqgame this is close to turns already: a turn can stand for a chosen
length of time, with the same fixed order of phases, and events end the
turn early. Jesse asked for "turn based 2d", and this keeps Aurora's
scales without real time.

### 5.3 SpaceMaster mode

A mode with no fog of war that can create and delete systems, change jump
points, edit bodies and minerals, spawn and move ships, set damage and
fuel, change races, grant technologies and create officers. It is used for
testing, debugging, building scenarios and refereeing. This is the same
idea as CDDA's debug menu and the plan's debug console.

### 5.4 What players and the manual say

The manual says the interface "prioritizes function over visual polish",
that it is "not a casual game", and compares its depth to Dwarf Fortress.
Player opinion could not be read here (see the sources table).

### 5.5 What sqgame takes

- Maps at more than one scale: galaxy, star system, body surface, ship
  interior, all on tiles (Jesse: "But i want tiles and turn based play").
  Section 5.6 shows tiled space is well tried.
- Ships as entities built from parts: the same shape as CDDA's vehicles
  and as the plan's fine-detail entities.
- Survey as the way the map is revealed.
- Turns that stand for a chosen time, phases in a fixed order, and events
  that end a turn early.
- A SpaceMaster-like console in the editor.
- Not taken: real time, its interface, any of its content.

### 5.6 Tiled, turn-based space: Starfinder and Star Fleet Battles

Jesse, 2026-12-17: "Starfinder had a good tile based space play. They got
the idea from old startrek tabletops. so its a general thing." Read: the
Starfinder starship combat rules on Archives of Nethys (aonsrd.com, the
"Starship Combat" page), and the Star Fleet Battles article on Wikiwand (a
Wikipedia mirror). Not read: Star Fleet Battles' own rulebook (the copies
found were a table of contents or a document site), and the history of
where Starfinder's rules came from, so that lineage is Jesse's, not
checked here.

**Starfinder starship combat:**

- A hex grid; each ship takes one hex whatever its size; hexes have no
  fixed distance.
- Six facings, one per hex side. Facing sets the firing arcs, the shield
  quadrants and the direction of travel.
- Each round runs three phases in order: engineering (repairs, power),
  helm (pilots move, lowest Piloting roll first, so the order changes each
  round; science officers act here too), gunnery (shots in helm order;
  damage lands only after every shot, so a ship hit this phase still
  fires).
- Movement: speed is hexes per round in a straight line. A turn is 60
  degrees, and a ship must move a set number of hexes between turns by its
  manoeuvrability (clumsy 4, poor 3, average 2, good 1, perfect 0).
- Crew stations: one captain, one pilot, a gunner per weapon mount, any
  number of engineers and science officers. Critical hits disable one
  system (life support, sensors, weapons, engines, power core).

**Star Fleet Battles** (Stephen V. Cole, 1979; Amarillo Design Bureau),
set in the Star Fleet Universe, an offshoot of Star Trek:

- Counters for ships, shuttles, seeking weapons and terrain on a hex map.
- Not "I go, you go": each turn is split into 32 impulses, and a chart
  says on which impulses a ship moves by its speed, one hex at a time.
- Running a whole fleet means a lot of record keeping.

**What sqgame takes:**

- Space is a tile map, as Jesse asked; both games show it works for ship
  combat. Both put space on one level, so the galaxy and star system maps
  can be single-level tile maps, with z-levels kept for surfaces and ship
  interiors.
- A round of fixed phases (Starfinder's engineering, helm, gunnery; Aurora's
  ordered steps) fits the engine's turns.
- Movement inside a turn on a chart, as Star Fleet Battles does it, is the
  turn-based form of Aurora's sub-pulses: faster ships step more often
  within one turn.
- Ships with crew at stations and systems that break one at a time are the
  fine-detail entities the plan already asks for.
- Both use hexes, while CDDA's ground map uses squares. Jesse chose
  squares for space too (2026-12-17), so the engine keeps one grid kind;
  the space review note adapts facing and turning to squares.

## 6. Setting and story: Universe and Campaign

Jesse, 2026-12-17: users load "a .sq cartridge containing the 'Universe'
and maybe another containing the 'Campaign' to use table top
terminology."

### 6.1 How others split them

| Tool | Rules | Setting | Story | Notes |
| --- | --- | --- | --- | --- |
| Tabletop games (general) | Core rulebook | Campaign setting book | Adventure or campaign module | Three layers; a group plays one adventure in one setting under one rule set |
| Foundry VTT | Game System package | | World package | A World has exactly one System, which "cannot be changed" after; Modules add content and can be turned on and off |
| Neverwinter Nights | The game | Hak paks (custom content) | Module | A module lists the haks it needs; a hak higher in the list wins; hak content overrides the module's own |
| CDDA | The engine and `core` | Mods with `modinfo.json` and dependencies | Scenarios (start conditions) | A world is made with a mod list; saves belong to that world |
| RPG Maker and EasyRPG | The engine | One project | Same project | Database and maps live in one project; no split |

### 6.2 What sqgame takes

- **Universe** = setting plus its rules data and entities (Jesse folds
  tabletop rules and setting together). **Campaign** = the story: start
  conditions, maps, placed entities, events, dialogue.
- A campaign names the universe it needs, with a version, as a Foundry
  World names its System and a NWN module names its haks.
- An optional third kind, an add-on that patches a universe, as Foundry's
  modules and CDDA's mods do. A question for Jesse.
- Saves record the universe and campaign and their versions. A changed
  universe can break a save (squared's extension research notes the same
  for Endless Sky plugins), so the loader checks versions and a universe
  may carry migrations.
- Both are squared cartridges of their own kinds, packed as `.sq`, merged
  by kind and id as squared's extension plan proposes.

### 6.3 Users' own stories

Fallout and films are commercial works. sqgame and its example content use
none of their names, characters, art, maps or writing. A user's own
cartridge is the user's own work and responsibility. Whether a fan rebuild
is allowed depends on more than copying assets or code; this is not legal
advice.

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
- Endless Sky: `copyright` (read for the first version of this document;
  Endless Sky is no longer part of the plan).
- Aurora 4X unofficial manual: sections 1.1, 2.3, 18.2, 18.5, and its
  contents page, read 2026-12-17.
- Neverwinter Nights wiki: Hakpack, read 2026-12-17.
- Foundry VTT: glossary, read 2026-12-17.
- Starfinder: "Starship Combat" on Archives of Nethys (aonsrd.com), read
  2026-12-17.
- Star Fleet Battles: Wikiwand's copy of the Wikipedia article, read
  2026-12-17.

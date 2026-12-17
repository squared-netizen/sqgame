# Plan: sqgame, a story engine with an editor and a player

Status: **vision revised from Jesse's words of 2026-12-17 (evening); not yet
confirmed.** The earlier vision (an editor and player on CDDA's engine,
confirmed the same afternoon) is replaced by this one. Nothing is built
until Sprint 1, a review of every system, is done and Jesse has accepted
it. Process: squared `docs/guidelines/planning.md`.

Research: [../research/editor-player.md](../research/editor-player.md)
(EasyRPG's editor and player, CDDA's systems and their sizes, rewrite
against port, Aurora 4X, how other tools split setting from campaign) and
[../research/sqgame.md](../research/sqgame.md) (CDDA's engine, map
editing, tile map editors). The plugin side rests on squared's extension
plan (squared `docs/plans/extensions.md`).

## Vision

Jesse's words, 2026-12-17 (afternoon):

> My vision is an EasyRPG style editor player setup. sqIDE with the sqgame
> plugin turns into the editor. while a dedicated player runs games on the
> engine. I want CDDA gameplay, the turn based maps, depth, etc.
>
> As proof of concept i want to get this setup to run vanilla CDDA. As a
> layered approach, where the raw engine in the editor is a debug build and
> the player is optimized for speed. The editor will allow complete control
> over every aspect of the engine, mod authoring, sprite drawing, etc. I
> also want users to be able to add entities and change mechanics.

Jesse's words, 2026-12-17 (evening):

> I dont want to actually use Endless sky code. it would not work, two very
> different engines. Its the space exploration style i was looking for like
> Aurora 4x but with a turn based 2d style.
>
> I am open to a complete rewrite of the engine and content. I just dont
> want some vibe coded crap. if we rewrite it from the ground we are going
> to have to go over every api, system and system boundary.
>
> i was thinking more EasyRPG and less hard coded CDDA. However, unlike
> EasyRPG i am ok with hard constraints, like being required to use a z
> level tile map, all entities having a fine level of detail, etc.

> Right because i want users to be able to tell stories with the engine.
> like a fan recreating Fallout by hand. [...] Or maybe someone want to
> recreate a movie or something they could load a .sq cartridge containing
> the "Universe" and maybe another containing the "Campaign" to use table
> top terminology.

Earlier scope, 2026-12-16: "the plugin should add a tile map editor screen
and some extra game specific commands to the code and gui editor. When the
run command is used another screen the game screen should launch."

Cleaned up (for Jesse to confirm or correct):

> sqgame is an engine for telling stories as turn-based games, with an
> editor and a player set up the way EasyRPG and RPG Maker are.
>
> - **A general engine with hard constraints.** Like EasyRPG, the engine
>   does not hard-code one game; the rules and content come from data the
>   editor edits. Unlike EasyRPG, every game accepts a few fixed
>   constraints: every world is a tile map with z-levels, every entity is
>   modelled at a fine level of detail, and play is turn-based.
> - **Universe and Campaign.** A game is loaded from `.sq` cartridges: a
>   **Universe** cartridge holds the setting, its rules data and its
>   entities; a **Campaign** cartridge holds a story played in that
>   universe. One universe can carry many campaigns.
> - **The editor** is sqIDE with the sqgame plugin. It runs a debug build
>   of the engine and gives complete control over it: maps, entities,
>   mechanics, sprites, universes and campaigns. Run opens the game screen
>   on what is being edited.
> - **The player** is a separate program that runs finished games on a
>   build of the engine made for speed.
> - **The first game** has CDDA's kind of gameplay: survival, turn-based,
>   on tile maps with z-levels and depth.
> - **A later game** is space exploration in the style of Aurora 4X, but
>   turn-based and in 2D. No Endless Sky code or content is used.
> - **Users tell their own stories.** A fan can rebuild a setting they
>   love by hand, or retell a film. sqgame ships none of that content; what
>   users make is theirs to answer for.
> - **Nothing is written by guesswork.** Before any engine code, every
>   API, system and system boundary is reviewed and written down.

## Open decision: rewrite the engine or port CDDA's

Jesse is open to either. The research (section 4) gives the costs; in
short:

| | Port CDDA's engine | Rewrite the engine |
| --- | --- | --- |
| What we start from | About 640,000 lines of CDDA C++ in `src/`, plus its content | Nothing; CDDA, EasyRPG and Aurora 4X as references |
| Vanilla CDDA as the proof | Yes, early | Only with a loader that reads CDDA's JSON and re-creates the rules its C++ holds, which is most of the work; otherwise a small first game of our own |
| General engine (EasyRPG-like) | No at first; CDDA's rules are spread through its C++ (`game.cpp` alone is 11,690 lines) and have to be pulled out later | Yes from the start; rules are data, the engine holds the constraints |
| squared's rules (`-fno-exceptions`, sq.errors, RAM first, named modules) | Broken until the port is rewritten piece by piece; CDDA throws exceptions | Met from the first line |
| Space exploration later | Large engine additions to a survival game's code | A planned system from Sprint 1 |
| Time to something playable | Shortest | Longest |
| Every system reviewed | Reviewed as found, then changed | Reviewed and designed before code |
| Licence | CDDA's, CC BY-SA 3.0, because its code and content are in it | Open again: no CDDA code or content means sqgame can choose |

The suggestion is to **rewrite**, with CDDA as the main reference and
Sprint 1 reviewing each of its systems before ours is designed. It fits
"more EasyRPG and less hard-coded CDDA", the space game and squared's own
rules. Its cost is that vanilla CDDA stops being the proof of concept; the
proof becomes a small first game of our own with CDDA's kind of gameplay.
This is question 1 below, and Sprints 2 onward wait on it.

## End goal

Written for the suggested rewrite. Where the port would differ, it says
so.

### Must (the first game)

- **The system review done and accepted** (Sprint 1): every system, its
  API and its boundaries written down in `docs/design/` and accepted by
  Jesse before its code starts.
- **The engine's hard constraints held in code**: a z-level tile map for
  every world; entities modelled at fine detail (body parts, materials,
  contents, parts that wear and break); turn-based time.
- **Universe and Campaign cartridges.** Two cartridge kinds, packed as
  `.sq`. A campaign names the universe it needs and its version; the
  player loads one universe and one campaign together; a save records
  both.
- **The player.** A separate program, built optimized (`-O3`, LTO), that
  runs a universe and campaign on the phone: title, new game, play, save,
  load.
- **The editor's engine.** The same engine built for debugging (`-Og`,
  symbols, sanitizers on request), started by sqIDE in test play.
- **Run and Run here** in sqIDE: start the debug engine on the current map
  and tile, the way RPG Maker's editor starts its player.
- **A debug console reachable from sqIDE**, with complete control over the
  running game (spawn, teleport, edit any entity, change time, reveal the
  map), the way CDDA's debug menu and Aurora's SpaceMaster mode work. Its
  commands appear in sqIDE's Commands search while the game runs.
- **Touch.** Playable with one hand on the phone through squared's input
  (one key, one act), with keyboard commands for a keyboard.
- **A small first game** with CDDA's kind of gameplay, as a universe and a
  campaign made in the editor. (With the port: vanilla CDDA instead.)
- **RAM and frame time recorded** on the phone, player and debug builds.

### Should (the editor)

- **The tile map editor screen** (Dec 16 scope): paints by symbol or id,
  z-levels, undo, stamps, fills, drawn with the universe's tileset.
- **Universe authoring**: entity types, materials, body plans, rules data,
  edited as forms with inheritance shown, checked against what the engine
  loads.
- **Campaign authoring**: start conditions, maps, placed entities, story
  events and dialogue, edited in the editor and run with Run here.
- **Mechanics**: the engine's event and condition data (CDDA's EOCs are
  the reference) edited in the Code editor with completion and checks.
- **Sprite drawing**: a sprite editor screen that draws tiles into the
  universe's tileset.
- **Tilesets a phone can hold**: pages of at most 2048 or 4096 pixels,
  loaded on demand.
- **Game commands** in the Code and GUI editors (Dec 16 scope): new map,
  new universe, new campaign, validate, run, run here, pack.

### Could

- **The space game's systems**: maps at more than one scale (a galaxy of
  star systems linked by jump points, a star system, a body's surface, a
  ship's interior as a z-level tile map), survey that reveals what is there,
  ships built from components, colonies and production, all turn-based.
  Question 4 asks how the tile map constraint applies to space.
- Hot reload of changed data into the running debug engine.
- A packaging command that bundles a universe and a campaign as a player
  install.
- Add-on cartridges that patch a universe (new entities, a rules change)
  without being a campaign, like Foundry's modules and CDDA's mods.
- A reader for CDDA's JSON, if vanilla CDDA is still wanted after the
  rewrite.

### Extension options

- **Content (data layer)**: universes, campaigns and add-ons as `.sq`
  cartridges, merged by kind and id as squared's extension plan proposes.
- **Editor (plugin layer)**: the sqgame plugin registers screens (tile map,
  sprites, entity forms), commands and `plugin.sqgame.` settings through
  squared's extension facilities.
- **Engine scripting**: Lua 5.4 only for small, stable hooks in squared's
  shared sandbox, if the event data is not enough. CDDA removed its Lua
  because its bindings broke constantly, so this waits for a real use.
- **Engine code**: a rule the data cannot express is a change to sqgame's
  engine, made in sqIDE's Code editor, reviewed like any system change.

### What sqgame ships, and what users make

sqgame and its own example content name no existing game, film or book
and copy none of their names, characters, art, maps or writing. Users can
build whatever stories they want in their own cartridges; those are theirs
to answer for. Whether a fan rebuild is allowed depends on more than
copying assets or code (names, characters and stories can be protected
too), so sqgame's docs make no promise about it. (Not legal advice.)

### The licence line

With the port, sqgame stays under CDDA's licence, CC BY-SA 3.0 (Jesse
agreed 2026-12-15). With the rewrite, no CDDA code or content is in sqgame,
and its licence is Jesse's choice again (question 3). Either way the engine
is its own program; sqIDE starts it and talks to it and does not link it,
so sqIDE keeps its own licence. This is the line EasyRPG draws between its
editor and player.

## Sprints

### Sprint 1: Review every system (before any code)

For each system below, one design note in `docs/design/` that says: what
the system owns; its API; its boundaries (what it reads from and writes to
other systems, and what it must never touch); its data and file formats;
its RAM budget; how the editor controls it; how CDDA does it (with the
files and their sizes), and Aurora 4X or EasyRPG where they apply; and the
decision. Each note goes to Jesse; a system's code starts only after he
accepts its note.

The systems, with the size of CDDA's code for each (rough, from file
names in CDDA's `src/`, so groups overlap a little):

| # | System | CDDA reference, about |
| --- | --- | --- |
| 1 | Ids, data loading, inheritance, cartridges (universe, campaign, add-ons) | 9,800 lines (`json`, `generic_factory`, `init`, `mod_manager`) |
| 2 | Coordinates and scales (tile, map, region, z-levels; later star system and galaxy) | 3,900 |
| 3 | The tile map: terrain, furniture, fields, map memory | 12,800 |
| 4 | The world map and regions (CDDA's overmap) | 19,600 |
| 5 | Map generation and placed maps | 13,000 |
| 6 | Time, turns and the scheduler; weather | 4,100 |
| 7 | Entities at fine detail: creatures, body parts, characters, NPCs | 91,700 |
| 8 | Items: materials, contents, containers, uses | 64,900 |
| 9 | Vehicles and ships built from parts | 29,400 |
| 10 | Combat: melee, ranged, projectiles, explosions, damage | 11,500 |
| 11 | Crafting, construction, recipes, activities | 50,600 |
| 12 | Events, conditions and dialogue (CDDA's EOCs and talkers) | 17,100 |
| 13 | AI and pathfinding | 13,400 |
| 14 | Sight, light and sound | part of 3; sounds 3,200 |
| 15 | Saving and loading | 8,100 |
| 16 | The game loop and actions (`game.cpp`, `do_turn.cpp`, `handle_action.cpp`) | 18,800 |
| 17 | Rendering and tilesets | 21,500 |
| 18 | UI and input | 45,900 |
| 19 | The debug console and test play | 18,200 |
| 20 | Space: galaxy, jump points, survey, ship design, colonies (Aurora 4X as reference) | none in CDDA |

- Repos: sqgame (the notes), squared (where a note finds something shared,
  such as the cartridge kinds).
- Done when: all twenty notes are accepted by Jesse, and the boundaries
  between them are drawn in one map of the systems.
- This sprint is the same for the port: the notes then describe CDDA's
  systems as they are and what the port changes.

### Sprint 2: The core, headless

Systems 1, 2, 3, 6 and 15: data loading and cartridges, coordinates, the
tile map with z-levels, turns, save and load. No screen; tests only.

- Repos: sqgame, squared.
- Done when: a universe and a campaign cartridge load, a map with z-levels
  is built and saved, and it reloads identical; RAM recorded.
- Waits on: question 1 and the Sprint 1 notes.

### Sprint 3: Entities at fine detail

Systems 7, 8, 9, 10 and 13: creatures with body parts, items with
materials and contents, vehicles from parts, combat, AI.

- Repos: sqgame.
- Done when: a test campaign plays out a fight between two creatures in a
  headless run, turn by turn, and the result is checked by tests.

### Sprint 4: The player on the phone

Systems 17, 18 and 16: a squared frontend, tile rendering, input with one
hand, the game loop.

- Repos: sqgame, squared.
- Done when: on Jesse's phone the first game runs from title to a saved and
  reloaded game, with RAM and frame time recorded in this plan.
- Waits on: question 5 (which phone and its RAM).

### Sprint 5: The editor runs the game

The sqgame plugin in sqIDE: Run and Run here start the debug engine in test
play; the debug console's commands show in sqIDE's Commands search; the
game screen opens as its own tab.

- Repos: sqIDE, sqgame (the plugin cartridge), squared (the extension
  plan's sprints).
- Done when: from sqIDE, Run here starts the game on a chosen tile and a
  debug command run from sqIDE (spawning an item) shows in the game.

### Sprint 6: The tile map editor screen

The Dec 16 screen over sqgame's own map format, with z-levels.

- Repos: sqIDE, sqgame.
- Done when: a map is made in the editor, saved into a campaign, and Run
  here opens it in the game.

### Sprint 7: Universes, campaigns and entities in the editor

Universe and campaign trees, new universe, new campaign, entity forms
with inheritance, event and dialogue editing with checks from the engine.

- Repos: sqIDE, sqgame.
- Done when: a new universe and campaign made only in sqIDE add a creature
  and an item, and both appear in the game started by Run.

### Sprint 8: Sprite drawing

A sprite editor screen for the universe's tileset.

- Repos: sqIDE, sqgame, sqgui (if its drawing tools are shared).
- Done when: a sprite drawn on the phone shows for a new entity in the
  game.

### If Jesse chooses the port

Sprint 1 stays. Sprints 2 to 4 become: CDDA builds under squared's tools
(clang, libc++, sqmake, its test suite passing); a squared frontend in
place of CDDA's SDL and curses layer (about 15,700 lines); vanilla CDDA on
the phone. Universe and campaign then start as CDDA's mod and scenario
data, and the general engine comes later by pulling rules out of the C++.

## Tasks

- Replace the template placeholder in
  `cartridge/tree/sq_pkg/sqgame/sqgame.cppm` when Sprint 2 starts.
- Change the cartridge's description ("The game engine from Cataclysm:
  DDA") and licence once question 1 and question 3 are answered.
- Propose the `universe` and `campaign` cartridge kinds in squared's
  extension plan.
- Write the plugin cartridge (`plugin.sqgame`) with its commands and
  settings section.
- Record build times, binary sizes, RAM and frame times in this plan as
  each sprint measures them.
- Keep the first research's tileset work (the composer in Lua, the UltiCa
  measurements) for Sprint 4.

## Questions for Jesse

1. **Rewrite or port:** the suggestion is to rewrite the engine, with
   CDDA, EasyRPG and Aurora 4X as references, and give up vanilla CDDA as
   the proof of concept. Is that the choice, or should sqgame port CDDA's
   engine and run vanilla CDDA first?
2. **The first game** (with the rewrite): a small game of our own with
   CDDA's kind of gameplay, or a reader for CDDA's JSON so its content runs
   where the engine supports it?
3. **The licence** (with the rewrite): CC BY-SA 3.0 was agreed because
   sqgame carried CDDA. Keep it, or choose another for an engine with no
   CDDA code?
4. **Space and the tile map:** is a star system or a galaxy also a tile map
   (a coarse grid with one z-level), or does the z-level tile map
   constraint apply to surfaces and ship interiors only?
5. **The phone for the first game:** which device and how much RAM?
6. **More hard constraints:** besides the z-level tile map, fine-detail
   entities and turns, which others? Candidates: one map grid size for all
   games, deterministic turns (same save and inputs give the same result),
   every entity saved whole.
7. **Universe, campaign and add-ons:** is a third kind, an add-on that
   changes a universe without being a story (Foundry's modules, CDDA's
   mods), wanted from the start, or later?
8. **The editor and the engine:** the editor starts the debug engine as its
   own program (EasyRPG's way), not inside sqIDE. Is that split right?

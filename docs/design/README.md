# sqgame design notes (Sprint 1)

One note per system or small group of systems, written before any code
(plan: [../plans/sqgame.md](../plans/sqgame.md), Sprint 1). Each note is a
proposal for Jesse to accept, correct or reject; a system's code starts
only after he accepts its note.

## How each note is laid out

Every note follows Jesse's research process (start from his vision,
research what exists and what its users and developers say, read the
source where it is open, then set an end goal of needed features plus
extension options) and the plan's list for Sprint 1:

1. **Jesse's vision for it:** his words, quoted, with where they come from.
2. **What exists:** CDDA first (files and sizes), then the other games and
   tools that do it well or badly, and what players and developers say.
3. **Responsibilities:** what the system owns, and what it must never touch.
4. **Data:** what it stores, its file formats, its RAM budget.
5. **Inputs and outputs:** what it reads from and writes to other systems,
   as an API sketch.
6. **Equivalence classes and transitions** (Jesse, 2026-12-18).
7. **Boundaries:** where it meets each neighbouring system.
8. **How the editor controls it.**
9. **Tests that prove it:** the old-school tests and input and output loops
   that show it works (Jesse, 2026-12-20: no replay; each system proven
   on its own).
10. **Proposal:** the decision put to Jesse.
11. **Open questions.**
12. **End goal and extension options:** needed features, then what users
    and later sprints can add.

## Design constraints for every note

- **Integers wherever they can reasonably be used** (Jesse, 2026-12-22:
  "this will allow use to avoid the inaccuracy and weirdness associated
  with floating point numbers. At least as much as possible."). Every
  quantity has an integer unit: grams, millimetres, millilitres, turns,
  per-mille for fractions and chances. Arithmetic runs in 64-bit integers
  with one rounding rule written in the data format specification.
  Floating point stays only where no reasonable integer form exists, such
  as the renderer's drawing, and each such use is named in its note.
- **Shared core systems with invariant resolution functions** (Jesse,
  2026-12-22): every sqgame universe has the same crafting, combat,
  design, vehicle piloting, stealth and similar systems. The skills tied to them
  always exist, even when a universe hides them, and the functions that
  resolve their actions (one ranged attack function for every ranged
  attack, for example) are fixed in the engine. Universes supply
  parameters, never the functions.
- **Core systems still to come** (Jesse, 2026-12-22): magic and psychic
  powers are core systems built later; cybernetics are in the first slice
  and prove some of the same mechanics first.
- Tiles and turns in every game, a z-level tile map for every world,
  entities at fine detail (the plan's hard constraints).

## The notes

Status is one of: not started, draft (waiting for Jesse), accepted.

Jesse accepts the notes in groups (2026-12-22, "In groups"): each group
gets a short summary, and he accepts or corrects it as a whole.

1. **World and map:** 2, 3, 4, 5, 6, 13, 20, 27. Accepted 2026-12-22
   ("Accept group 1"), including our parts: the four thread groups,
   A* pathfinding and space as more scales.
2. **Agents and minds:** 21, 23, 24, 25, 29. Accepted 2026-12-22
   ("Accept group 2"), including our parts: four capacity tiers, Focus as
   the thinking budget, memories and relationships as proposed, the
   behaviour VM as optional, and note 29's assumptions (stamina from
   Endurance, theory doesn't rust, the draft band names, a squadmate
   refusing an order).
3. **Combat and bodies:** 7, 10, 14. Accepted 2026-12-22 ("Accept group
   3"), including our parts: the component store with never-reused world
   ids, three detail levels with Cast members never counted away, the
   ranged hit chance from the roll's own terms, and sight and sound as
   proposed.
4. **Crafting and design:** 8, 9, 11, 30. Accepted 2026-12-22 ("Accept
   group 4"), including our parts: four part grades capped by tool
   quality, shallow first families, CDDA's pockets and one place per
   item, the vehicle part grid, and the design relations and budgets.
5. **Dramas and history:** 12, 22, 26, 28, 31. Accepted 2026-12-22
   ("Accept group 5"), including our parts: priority where Cast members
   live, Polti's situations and a pacing setting, history events with
   causes and summaries, dialogue acts before PEG text, and CDDA's bubble
   size to start.
6. **Engine and tools:** 1, 15, 16, 17, 18, 19. Accepted 2026-12-22
   ("Accept group 6"), including our parts: one inheritance rule, strict
   checks, dependency closure for records (art as "Only new art"),
   per-component saving in region files, one verb table for every actor,
   animation on the screen's clock, the layout as data, and one debug
   command list.

All 31 notes are accepted, so Sprint 1 is done (2026-12-22).

| # | System | Note | Status |
| --- | --- | --- | --- |
| 1 | Ids, data loading, inheritance, cartridges, sharing | [01-data-and-cartridges.md](01-data-and-cartridges.md) | accepted |
| 2 | Coordinates and scales | [02-coordinates.md](02-coordinates.md) | accepted |
| 3 | The tile map | [03-tile-map.md](03-tile-map.md) | accepted |
| 4 | The world map and regions | [04-world-map.md](04-world-map.md) | accepted |
| 5 | Map generation and placed maps | [05-map-generation.md](05-map-generation.md) | accepted |
| 6 | Time, turns and the scheduler; weather | [06-turns-and-scheduler.md](06-turns-and-scheduler.md) | accepted |
| 7 | Entities at fine detail | [07-entities.md](07-entities.md) | accepted |
| 8 | Items | [08-items.md](08-items.md) | accepted |
| 9 | Vehicles and ships | [09-vehicles.md](09-vehicles.md) | accepted |
| 10 | Combat | [10-combat.md](10-combat.md) | accepted |
| 11 | Crafting, construction, recipes, activities | [11-crafting.md](11-crafting.md) | accepted |
| 12 | Authored events, conditions and dialogue | [12-events-and-dialogue.md](12-events-and-dialogue.md) | accepted |
| 13 | Pathfinding and movement | [13-pathfinding.md](13-pathfinding.md) | accepted |
| 14 | Sight, light and sound | [14-sight-light-sound.md](14-sight-light-sound.md) | accepted |
| 15 | Saving and loading | [15-saving.md](15-saving.md) | accepted |
| 16 | The game loop and actions | [16-game-loop.md](16-game-loop.md) | accepted |
| 17 | Rendering and tilesets | [17-rendering.md](17-rendering.md) | accepted |
| 18 | UI and input | [18-ui-and-input.md](18-ui-and-input.md) | accepted |
| 19 | The debug console, test play and decision traces | [19-debug-console.md](19-debug-console.md) | accepted |
| 20 | Space | [20-space.md](20-space.md) | accepted |
| 21 | The agent model and the Mind | [21-agent-model.md](21-agent-model.md) | accepted |
| 22 | World history | [22-history.md](22-history.md) | accepted |
| 23 | Memories, beliefs and news | [23-memories-and-news.md](23-memories-and-news.md) | accepted |
| 24 | The relationship graph | [24-relationships.md](24-relationships.md) | accepted |
| 25 | The behaviour VM and evolution | [25-behaviour-vm.md](25-behaviour-vm.md) | accepted |
| 26 | Dialogue acts and PEG text | [26-dialogue-acts.md](26-dialogue-acts.md) | accepted |
| 27 | Travel and fast-forward | [27-travel.md](27-travel.md) | accepted |
| 28 | Top-down world simulation, scaling and reducing | [28-scaling-and-reducing.md](28-scaling-and-reducing.md) | accepted |
| 29 | Skills, attributes, creature types and action verbs | [29-vocabulary.md](29-vocabulary.md) | accepted |
| 30 | The design skill | [30-design-skill.md](30-design-skill.md) | accepted |
| 31 | The Cast and dramas | [31-cast-and-dramas.md](31-cast-and-dramas.md) | accepted |
| 32 | Acts that cross scales | [32-cross-scale-acts.md](32-cross-scale-acts.md) | draft |

## The map of the systems

A first draw of the boundaries, for Jesse to correct with the notes. An
arrow reads "is read or driven by"; every system reads its records through
1, and every change to the world goes through the game loop (16) or, from
worker threads, through the turn boundary (6).

```mermaid
flowchart LR
  subgraph Data
    D1[1 Data and cartridges]
    D29[29 Vocabulary]
  end
  subgraph World
    W2[2 Coordinates]
    W4[4 World map]
    W5[5 Map generation]
    W3[3 Tile map]
    W28[28 Scaling and reducing]
    W20[20 Space]
  end
  subgraph Things
    T7[7 Entities]
    T8[8 Items]
    T9[9 Vehicles]
    T11[11 Crafting]
    T30[30 Design skill]
    T10[10 Combat]
  end
  subgraph Minds
    M21[21 Agent model]
    M23[23 Memories and news]
    M24[24 Relationships]
    M22[22 History]
    M26[26 Dialogue acts]
    M25[25 VM, optional]
    M31[31 Cast and dramas]
  end
  subgraph Time
    L6[6 Turns and scheduler]
    L16[16 Game loop]
    L27[27 Travel]
    L13[13 Pathfinding]
    L14[14 Sight and sound]
    L12[12 Authored events]
    L15[15 Saving]
  end
  subgraph Screen
    S17[17 Rendering]
    S18[18 UI and input]
    S19[19 Debug console]
  end
  D29 --> T7 & M21 & T11 & T30 & L16
  W2 --> W3 & W4
  W4 --> W5 --> W3
  W28 --> W4 & T7
  T11 --> T8 & T9
  T30 --> T11
  T7 --> T10
  W3 --> L13 & L14
  L14 --> M23
  M23 --> M21
  M24 --> M21
  M22 --> M23 & M24
  M25 -.-> M21
  M26 <--> M21
  M21 -- acts --> L16
  S18 -- player's acts --> L16
  L16 --> L6
  L6 -- turn boundary --> M31 & W28
  M31 --> M22
  L27 --> L6
  L12 --> L16
  W20 --- W28
  L16 --> S17
  S19 --> L16
  L15 --- L6
```

## Specifications sqgame will need

Jesse, 2026-12-21: "a lot needs designed and a few specifications will be
needed." A specification is a written contract other systems, the editor
or players' cartridges depend on, so it must be exact and versioned. The
list grows as the notes are written. Written specs are in
[../specs/](../specs/README.md); Sprint 2's six come first (Jesse,
2026-12-22, "Sprint 2 specs first").

| Specification | Why it is needed |
| --- | --- |
| [Data format](../specs/data-format.md) | Every cartridge, the editor and the engine read the same files, so ids, kinds, inheritance, merge rules, integer units and the rounding rule must be exact. |
| [Cartridge manifest and share pack](../specs/cartridges.md) | Universes, campaigns, adventures, add-ons and shared packs name what they need and must close over their references, from one character card to a universe (1). |
| [Coordinate ladder](../specs/coordinates.md) | Every spatial system converts between tile, chunk, block, region and world; one table of sizes keeps them in step (2). |
| Map layout format | The tile map editor writes it and map generation reads it; rows, palettes, variants and nested pieces must be exact (5). |
| [Save format](../specs/save-format.md) | Saves must load across engine and universe versions, with migrations (15). |
| [Item kind and pocket schema](../specs/items.md) | Items, crafting, designs and the HUD's inventory all depend on the same pockets and limits (8). |
| [Damage types and armour](../specs/damage.md) | Combat, items, designs and bodies must agree on Jesse's pointwells: HP and PDC for living things, SDC for objects, PV against DR per physical type and ER per energy type, the tenfold step, pass-through splits, the sensitive flag (10, 7, 8, 3; `docs/research/pointwells-notes.md`). |
| Event, condition and effect vocabulary | Campaign authors write against it and the editor completes from it; it must stay small and exact (12). |
| History event schema | Memories, relationships, dramas, sifting and the history browser all refer to events by id and cause (22). |
| Dialogue act vocabulary and grammar format | The parser, the agent model and every universe's grammars meet at the act (26). |
| [HUD layout and bindings](../specs/hud.md) | Universes and campaigns carry the HUD as data and players rebind it; panels, anchors and verb bindings must be exact (18). |
| [Tileset and animation format](../specs/tileset.md) | The sprite editor writes it, the renderer reads it, and universes share it; pages, layers, keys and cell swaps (17). |
| [Multi-scale map model](../specs/map-model.md) | Jesse wants the map system to handle very different scales before anything else is built on it: nested grids (system, planet, station, ships), each with one cell size, placed in a parent with a position and facing; storey cells (1 m by 1 m by one storey, about 3 m, the exact height set here) with cell shapes and integer heights inside a cell (2, 3, 20, 28). |
| Entity footprint (in [the entity model](../specs/entity-model.md)) | Entities larger than one square, tabletop style, touch movement, pathfinding, sight, combat and saving (7, 13). |
| [Resolution functions](../specs/resolution.md) | Each core system's invariant functions (ranged attack, melee, defence, craft, design evaluation, piloting, stealth) and their integer parameters are what every universe's content feeds; they must be exact and stable (29, Jesse 2026-12-22). |
| [Command registry](../specs/commands.md) | The player's console and sqIDE's Commands search must list the same commands with typed arguments (19). |
| [Entity model](../specs/entity-model.md) | Objects, creatures and agents share one layout that crafting, combat, saving and the editor all walk. |
| [Skill definition](../specs/skills.md) | Core skills are fixed and only hidable, universes add their own, and each skill states its usable states, specializations, outcome bands and whether failure is concealed (29). |
| [Attribute and derived-value table](../specs/attributes.md) | Every system that reads Strength, Speed, Focus or Perception must use the same integer formulas and bands (29). |
| [Verb table](../specs/verbs.md) | The HUD, the agent model and the game loop must agree on each verb's preconditions, time cost and effects, for the player and NPCs alike (29, 21). |
| [Player program and game loop](../specs/player-app.md) | Screens, threads, saving and the loop on the phone must agree with squared's App and every system's turn (16, 15, 28). |
| [Bubble view snapshot](../specs/bubble-view.md) | The model and the renderer meet only at this snapshot: sight, memory, light and events as integers (14, 17). |
| Genome and character card | The genome's layout and its text form are what a character-bible entry carries between games and players (21, 31). |
| Frame family and relation forms | Designs made in play are content; their relations and budgets must be exact for designs to be valid in any universe that has the family (30). |
| Material, process, part and component records | The crafting chain is shared by items, vehicles, construction, designs and the macro count of facilities (11). |
| [Minds and hand-written behaviour](../specs/behaviour.md) | Creatures' behaviours, the agent controller's domains and decision trees, and thinking budgets are what every universe's people run on (21, Sprint 3). |
| [Vehicles, vessels and crossing grids](../specs/vehicles.md) | Vehicles are vessel grids built from parts; how they move, turn and crash, and how entities cross between grids through openings and hull breaches, must agree with the map model (9, 20, Sprint 3). |
| Drama proposal and handover | A drama on another thread changes the world only through these deltas at a turn boundary, so their shape is a contract between threads (31). |
| Level records and reduce, scale and catch-up rules | Scaling must keep totals equal across levels and between universes' rules (28). |
| [Stored chunk and difference format](../specs/stored-chunks.md) | Disk use rests on it, and saves must stay readable across versions (28, 15). |

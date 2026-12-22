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

## The notes

Status is one of: not started, draft (waiting for Jesse), accepted.

| # | System | Note | Status |
| --- | --- | --- | --- |
| 1 | Ids, data loading, inheritance, cartridges, sharing | [01-data-and-cartridges.md](01-data-and-cartridges.md) | draft |
| 2 | Coordinates and scales | [02-coordinates.md](02-coordinates.md) | draft |
| 3 | The tile map | [03-tile-map.md](03-tile-map.md) | draft |
| 4 | The world map and regions | [04-world-map.md](04-world-map.md) | draft |
| 5 | Map generation and placed maps | [05-map-generation.md](05-map-generation.md) | draft |
| 6 | Time, turns and the scheduler; weather | [06-turns-and-scheduler.md](06-turns-and-scheduler.md) | draft |
| 7 | Entities at fine detail | [07-entities.md](07-entities.md) | draft |
| 8 | Items | [08-items.md](08-items.md) | draft |
| 9 | Vehicles and ships | [09-vehicles.md](09-vehicles.md) | draft |
| 10 | Combat | [10-combat.md](10-combat.md) | draft |
| 11 | Crafting, construction, recipes, activities | [11-crafting.md](11-crafting.md) | draft |
| 12 | Authored events, conditions and dialogue | [12-events-and-dialogue.md](12-events-and-dialogue.md) | draft |
| 13 | Pathfinding and movement | [13-pathfinding.md](13-pathfinding.md) | draft |
| 14 | Sight, light and sound | [14-sight-light-sound.md](14-sight-light-sound.md) | draft |
| 15 | Saving and loading | [15-saving.md](15-saving.md) | draft |
| 16 | The game loop and actions | [16-game-loop.md](16-game-loop.md) | draft |
| 17 | Rendering and tilesets | | not started |
| 18 | UI and input | | not started |
| 19 | The debug console, test play and decision traces | | not started |
| 20 | Space | | not started |
| 21 | The agent model and the Mind | [21-agent-model.md](21-agent-model.md) | draft |
| 22 | World history | [22-history.md](22-history.md) | draft |
| 23 | Memories, beliefs and news | [23-memories-and-news.md](23-memories-and-news.md) | draft |
| 24 | The relationship graph | [24-relationships.md](24-relationships.md) | draft |
| 25 | The behaviour VM and evolution | [25-behaviour-vm.md](25-behaviour-vm.md) | draft |
| 26 | Dialogue acts and PEG text | [26-dialogue-acts.md](26-dialogue-acts.md) | draft |
| 27 | Travel and fast-forward | [27-travel.md](27-travel.md) | draft |
| 28 | Top-down world simulation, scaling and reducing | [28-scaling-and-reducing.md](28-scaling-and-reducing.md) | draft |
| 29 | Skills, attributes, creature types and action verbs | [29-vocabulary.md](29-vocabulary.md) | draft |
| 30 | The design skill | [30-design-skill.md](30-design-skill.md) | draft |
| 31 | The Cast and dramas | [31-cast-and-dramas.md](31-cast-and-dramas.md) | draft |

## The map of the systems

Drawn once the notes exist (Sprint 1's done-when asks for one map of
every boundary).

## Specifications sqgame will need

Jesse, 2026-12-21: "a lot needs designed and a few specifications will be
needed." A specification is a written contract other systems, the editor
or players' cartridges depend on, so it must be exact and versioned. The
list grows as the notes are written.

| Specification | Why it is needed |
| --- | --- |
| Data format | Every cartridge, the editor and the engine read the same files, so ids, kinds, inheritance and merge rules must be exact. |
| Cartridge manifest and share pack | Universes, campaigns, adventures, add-ons and shared packs name what they need and must close over their references, from one character card to a universe (1). |
| Coordinate ladder | Every spatial system converts between tile, chunk, block, region and world; one table of sizes keeps them in step (2). |
| Map layout format | The tile map editor writes it and map generation reads it; rows, palettes, variants and nested pieces must be exact (5). |
| Save format | Saves must load across engine and universe versions, with migrations (15). |
| Item kind and pocket schema | Items, crafting, designs and the HUD's inventory all depend on the same pockets and limits (8). |
| Damage types and armour | Combat, items, designs and bodies must agree on damage by type against materials and layers (10, 7). |
| Event, condition and effect vocabulary | Campaign authors write against it and the editor completes from it; it must stay small and exact (12). |
| History event schema | Memories, relationships, dramas, sifting and the history browser all refer to events by id and cause (22). |
| Dialogue act vocabulary and grammar format | The parser, the agent model and every universe's grammars meet at the act (26). |
| Entity model | Objects, creatures and agents share one layout that crafting, combat, saving and the editor all walk. |
| Skill definition | Skills can be added, hidden or changed by data, and each states when it can be used (the design skill's invariant). |
| Attribute and derived-value table | Every system that reads strength, speed or carry weight must use the same formulas and bands (29). |
| Verb table | The HUD, the agent model and the game loop must agree on each verb's preconditions, time cost and effects, for the player and NPCs alike (29, 21). |
| Genome and character card | The genome's layout and its text form are what a character-bible entry carries between games and players (21, 31). |
| Frame family and relation forms | Designs made in play are content; their relations and budgets must be exact for designs to be valid in any universe that has the family (30). |
| Material, process, part and component records | The crafting chain is shared by items, vehicles, construction, designs and the macro count of facilities (11). |
| Drama proposal and handover | A drama on another thread changes the world only through these deltas at a turn boundary, so their shape is a contract between threads (31). |
| Level records and reduce, scale and catch-up rules | Scaling must keep totals equal across levels and between universes' rules (28). |
| Stored chunk and difference format | Disk use rests on it, and saves must stay readable across versions (28, 15). |

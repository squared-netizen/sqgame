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
| 1 | Ids, data loading, inheritance, cartridges, sharing | | not started |
| 2 | Coordinates and scales | | not started |
| 3 | The tile map | | not started |
| 4 | The world map and regions | | not started |
| 5 | Map generation and placed maps | | not started |
| 6 | Time, turns and the scheduler; weather | | not started |
| 7 | Entities at fine detail | | not started |
| 8 | Items | | not started |
| 9 | Vehicles and ships | | not started |
| 10 | Combat | | not started |
| 11 | Crafting, construction, recipes, activities | | not started |
| 12 | Authored events, conditions and dialogue | | not started |
| 13 | Pathfinding and movement | | not started |
| 14 | Sight, light and sound | | not started |
| 15 | Saving and loading | | not started |
| 16 | The game loop and actions | | not started |
| 17 | Rendering and tilesets | | not started |
| 18 | UI and input | | not started |
| 19 | The debug console, test play and decision traces | | not started |
| 20 | Space | | not started |
| 21 | The agent model and the Mind | | not started |
| 22 | World history | | not started |
| 23 | Memories, beliefs and news | | not started |
| 24 | The relationship graph | | not started |
| 25 | The behaviour VM and evolution | | not started |
| 26 | Dialogue acts and PEG text | | not started |
| 27 | Travel and fast-forward | | not started |
| 28 | Top-down world simulation, scaling and reducing | | not started |
| 29 | Skills, attributes, creature types and action verbs | | not started |
| 30 | The design skill | | not started |
| 31 | The Cast and dramas | | not started |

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
| Entity model | Objects, creatures and agents share one layout that crafting, combat, saving and the editor all walk. |
| Skill definition | Skills can be added, hidden or changed by data, and each states when it can be used (the design skill's invariant). |

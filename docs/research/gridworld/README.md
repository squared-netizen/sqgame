# GridWorld: Jesse's tile map prototype (design input)

GridWorld is Jesse's own learning project: a discrete 3D tile map with
entities, components, triggers, several connected maps, saving, and a small
critter game, played in a terminal. He sent it on 2026-12-20 "for the
documentation". It is design input for sqgame, like his
[agent notes](../agent-architecture-notes.md),
[world notes](../world-design-notes.md) and [HUD sketch](../hud-sketch/README.md).
It is not sqgame code, and nothing here is decided by it: each idea still goes
through its system's Sprint 1 design note.

- [workspace/](workspace/) is the workspace as he sent it, unchanged: a
  squared-pg workspace made from `template.term.edu.cpp@0.3.0` (C++20,
  `sqmake run`, `sqmake test`).
- [workspace/docs/objectModel.md](workspace/docs/objectModel.md) is his
  description of the whole model. Start there.
- Code: about 5,400 lines in `workspace/sq_app/src/` and 3,250 lines of tests
  in `workspace/sq_app/test/` (15 test files).

## What it shows, by Sprint 1 system

The numbers are the systems in Sprint 1 of [the plan](../../plans/sqgame.md).

| # | System | What GridWorld does | Where |
| --- | --- | --- | --- |
| 2 | Coordinates | Signed `Coord {x, y, z}`, no clamping; z = 0 is ground, z > 0 height, z < 0 depth. Out of bounds counts as solid. | `gridworld.cppm` |
| 3 | The tile map | Dense `Grid3<Cell>`, one z-level contiguous. A `Cell` is 8 bytes (tile id, per-tile flags, 16-bit state, light) and holds every fact about the tile, with no side layers. Tile kinds are shared `TileDef`s; a cell's flags start from its kind and can diverge (an open door, `Seen`). | `gridworld.cppm` |
| 3, 17 | Glyphs | Every tile kind and entity has a character and may carry a texture region (atlas, x, y, w, h). The model carries the region and never draws. | `gridworld.cppm`, `view.cppm` |
| 4, 27 | Several maps and travel | A `Realm` keeps named maps; visited maps stay in memory, frozen, and only the active one is simulated. Anchors name tiles, edges say where walking off a side goes, and a `Train` component carries riders between maps. | `realm.cppm`, `caretaker.cppm` |
| 5 | Placed maps | Text `.map` files: a legend, one block per z-level, then anchors, triggers, edges and entities. Errors carry line numbers. | `mapLoader.cppm`, `assets/*.map` |
| 7, 21 | Entities and components | Generational entity handles; an entity knows only its place and glyph. Everything else is a component, any plain struct, attached with `add/get/has/remove` and walked by systems with `each<A, B>`. Creature kinds are data records with inheritance (the typed-object pattern), not C++ types. | `gridworld.cppm`, `critters.cppm` |
| 8 | Carrying | An entity stands on a tile or is carried, never both. Inventories are intrusive lists; no cycles; dropping a carrier drops what it holds. | `gridworld.cppm` |
| 12 | Triggers and events | `Link` triggers move an entity at once; `Exit` and `Named` triggers become events the game drains each turn. Triggers fire on enter, leave or use, and never on arrival, so links cannot loop. | `gridworld.cppm`, `realm.cppm` |
| 13 | Movement | `move` walks and follows the rules; `moveTo` places and fires nothing. Climbing tries a link, then the tile straight above or below, then the nearest stairs within 8 tiles. | `gridworld.cppm` |
| 14 | Sight | Cell-by-cell line of sight: opaque cells block, floors block the level below except at stairs, a diagonal squeeze between two walls blocks. `reveal` marks tiles `Seen`. | `gridworld.cppm` |
| 15 | Saving and loading | One text format for maps and saves: cells that differ from their kind, and every entity with its components. A registry gives each component one function for both directions. Entity ids are renumbered and fixed up on load; missing fields keep defaults, unknown names are errors. | `worldFile.cppm` |
| 16, 18 | Game loop and screens | A generic screen state machine for menus, with single-key screens for play (vim keys). The game loop is the game's: each action that takes time runs the critter systems, the trains and `realm.process()`. | `stateMachine.cppm`, `caretaker.cppm` |
| 19 | Debug tools | An inspector with screens for every part of a world: map browser with fog, tile detail, tile kinds, entities, components and vision from any tile. A game's components show up once registered. | `inspector.cppm` |

## Points to carry into the design notes

- **8 bytes a tile.** The full cell size bears on system 28 and Jesse's
  question of 2026-12-20 about world size: every tile that exists costs
  8 bytes before entities, so maps have to be made only where they are
  needed, as CDDA does.
- **The model never draws.** Drawing reads the world through its public
  queries (`view::look`), which is the split the editor and the player need.
- **Components without registration**, plus a registry only for what is
  saved and what the inspector shows.
- **Frozen maps.** Only the active map is simulated; system 28 adds how a
  frozen place catches up.
- **Handles change when an entity crosses maps.** Worth deciding again in
  system 1 or 7, since a world-wide history (system 22) needs ids that last.

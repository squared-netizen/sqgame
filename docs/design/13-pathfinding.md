# 13. Pathfinding and movement

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 13 in the plan's Sprint 1.

How anything gets from here to there inside the bubble: walking, climbing,
swimming, flying, through doors and up stairs, by A* over the tile map.
Long trips are travel (27); deciding where to go is the agent model (21).

## 1. Jesse's vision

Tap any tile to walk there, by default (HUD sketch, 2026-12-18). A route
finder takes the first suitable route, not always the best (world notes).

## 2. What exists

**CDDA:** `pathfinding.cpp` (`map::route`, about 1,246 lines) tied to the
map, vehicles and game; `simple_pathfinding` (661 lines), a generic A*
on a grid used at overmap scale, is free of the game.

**GridWorld:** `move` follows rules and fires triggers; `moveTo` places
and fires nothing; climbing tries a link, then above or below, then the
nearest stairs within 8 tiles.

## 3. Responsibilities

Move one step with the rules (move costs from terrain and furniture,
doors, climbing, swimming); A* paths in the bubble with per-mover costs
(a creature that cannot open doors, a flier); path caching and
invalidation when tiles change.

It must never move an entity without the game loop charging time.

## 4. Data

Move cost per terrain and furniture (3), mover profile (walks, climbs,
swims, flies, opens doors), path (list of points), cache keyed by start,
goal and profile.

## 5. Inputs and outputs

Gives `step(entity, dir)`, `path(entity, goal) -> points or none`. Reads
3, 7; writes positions through 7.

## 6. Equivalence classes and transitions

Step result: moved, blocked, alternate (door opens, attack, climb). Path
state: found, partial (best so far within budget), none.

## 7. Boundaries

21 chooses goals; 27 takes over beyond the bubble; 9 for vehicles; 14 for
seeing where to go.

## 8. How the editor controls it

The debug console draws a path for any mover between two tiles.

## 9. Tests that prove it

Paths are valid step by step; blocked goals give none quickly; a mover
that cannot open doors routes around them; changing a tile invalidates
cached paths through it; the search stays within its node budget.

Large entities (Jesse, 2026-12-22): paths plan the reference cell and
check the whole footprint fits, with each cell annotated with the largest
footprint that fits there (clearance, as in Harabor and Botea's annotated
A*), so movers of every size share one map.

## 10. Proposal

A generic A* (like CDDA's simple pathfinding) over sqgame's map with
mover profiles and a node budget per search, GridWorld's step rules.

## 11. Open questions

None for Jesse.

## 12. End goal and extension options

Needed as above. Extension: flow fields for crowds if needed.

## Sources

- Earlier research in this repo (`docs/research/sqgame.md` 1.8).
- GridWorld README in this repo.

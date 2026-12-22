# 3. The tile map: terrain, furniture, fields and map memory

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 3 in the plan's Sprint 1.

What each tile is made of in the reality bubble: its terrain, the
furniture on it, the fields over it (fire, smoke, gas, blood), its light,
and what each agent remembers of it.

## 1. Jesse's vision

Hard constraint: every world is a tile map with z-levels (2026-12-17). His
GridWorld prototype (2026-12-20) shows how he likes a tile modelled: one
8-byte cell holding every fact about the tile, no side layers.

## 2. What exists

**CDDA** (about 12,800 lines): terrain and furniture as separate JSON
types on each tile; fields (fire, smoke, acid, blood) as a list per tile
with intensity and age; traps; items on tiles; map memory per player.
Submaps of 12 by 12 tiles are the unit of storage.

**GridWorld:** a dense `Grid3<Cell>`, one z-level contiguous; a cell is 8
bytes (tile id, flags, 16-bit state, light); tile kinds are shared
definitions; a cell's flags start from its kind and may change (an open
door, seen).

## 3. Responsibilities

Terrain and furniture per tile; fields; triggers (traps, links between
maps and the like, placed here and run by system 12); per-tile state
(open, broken, burnt); light; the bubble's chunks in memory; map memory (what each agent
has seen, kept by system 23 for NPCs, here for the player's view).

It must never hold entities (7 holds them, with a per-tile index for fast
lookup) or draw anything (17).

## 4. Data

Proposal, from GridWorld grown for furniture and fields:

```text
Cell (8 bytes)   terrain id (16), furniture id (16), flags (16),
                 state (8), light (8)
Field layer      sparse: (tile, kind, intensity, age), only where present
Trigger layer    sparse, only where present: (tiles covered, cause,
                 condition, effects, hidden, repeat), with cause,
                 condition and effects from system 12's fixed lists;
                 a cell can hold several triggers, and one trigger can
                 have several effects (Jesse, 2026-12-22: "the trigger
                 layer should allow multiple trigger aswell.", then
                 "Both")
TerrainDef,      data records: materials (11), move cost, flags (opaque,
FurnitureDef     flammable, climbable), what breaking or burning leaves
Chunk            16 × 16 × z cells + its sparse fields, stored compressed
```

Fields go in a sparse layer because most tiles have none; the cell stays
8 bytes. Triggers are the same (Jesse, 2026-12-22: "maybe a generic
trigger layer? so transitions, traps, etc all use the same machinery ?",
where transitions means "Links between maps"): one machinery for traps
(a hidden trigger with a damage effect, found through awareness, 14),
links between maps (stairs, a shuttle hatch, a door to another area: a
trigger with a move effect, as GridWorld's link and exit triggers) and
authored events placed on tiles. Causes: enter, leave, use, touch,
notice, time. In this note "transitions" (section 6) still means a tile's
state changes, which do not go through triggers. RAM for the bubble's cells: about 3 MB (system 28).

## 5. Inputs and outputs

Gives: terrain, furniture, fields and light at a point; `change(point,
...)` for construction, damage and fields; neighbours and passability for
13 and 14. Writes only its own chunks.

## 6. Equivalence classes and transitions

Tile states from its definitions: intact, marked, damaged, broken, burnt,
open, closed. Terrain and furniture are objects for damage (Jesse's
pointwells, 2026-12-22): SDC, DR per physical type and ER per energy type
from their materials and thickness, so a shot can pass through a wall
with the split that system 10 gives. Field states: spreading, steady, decaying, gone. Each definition
lists its transitions (wall to rubble when broken).

## 7. Boundaries

3 owns tiles; 5 fills them; 7 owns what stands on them; 11 builds on them;
14 reads them for sight and light; 28 decides which chunks exist in
memory.

## 8. How the editor controls it

The tile map editor (Sprint 6) paints terrain and furniture by symbol or
id on any z-level. The debug console changes any tile or field.

## 9. Tests that prove it

Cell layout is 8 bytes (a static check); fields spread and decay by their
rules on table cases; breaking each terrain gives what its definition
says; a chunk round-trips through compression unchanged.

Cell shapes (Jesse, 2026-12-22, "Yes, storey cells"): every cell is
1 m by 1 m by one storey, all the same size, so each holds the same
volume for fluids, gas and mass. A cell has a shape (full, half, ramp or
stairs facing one of four ways, low ceiling) and a floor or top height in
whole-number steps inside the cell, so slopes are made of shaped cells
and heights stay integers. Volume for fluids and gas is the cell's open
part, worked out from its shape in integer units. Storage: chunks
as palettes with a single-value shortcut (Minecraft's sections, Veloren's
default block), so the 8-byte cell is the logical cell and storage is
about a byte a cell or less (`docs/research/first-slice-and-tiles.md`).

## 10. Proposal

GridWorld's 8-byte cell with terrain and furniture ids side by side, a
sparse field layer, data-defined transitions.

## 11. Open questions

1. Settled 2026-12-22: neither of the two offered. Jesse proposed "a
   generic trigger layer" for traps and links between maps, with "a fixed
   list for as many trigger types as reasonable, maybe the most common for
   speed and ease. But this is maybe where those later lua hook go." See
   section 4 and system 12.

## 12. End goal and extension options

Needed: cells, fields, transitions, chunks. Extension: universes add
terrain, furniture and field kinds.

## Sources

- GridWorld README and `docs/objectModel.md` in this repo.
- CDDA's tile model from the earlier research (`docs/research/sqgame.md`).

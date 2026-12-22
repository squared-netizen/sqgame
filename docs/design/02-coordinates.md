# 2. Coordinates and scales

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 2 in the plan's Sprint 1.

Where everything is, at every scale from a tile to a dimension, with
conversions that cannot be mixed up by accident.

## 1. Jesse's vision

> Scales: dimension, universe, galaxy, solar system, world, nation (land
> mass), city (region), community (local area), agent (player or NPC).
> (world notes, 2026-12-18)

Hard constraints: every world is a tile map with z-levels; one square grid
for every map, space included (2026-12-17).

## 2. What exists

**CDDA** (`coordinates.h` and `.cpp`, about 1,470 lines): x right, y down,
z up, z in -10 to 10. Scales: map square, submap (12 by 12), overmap
terrain (24 by 24, the unit of map generation), overmap (180 by 180
overmap terrains). Origins: absolute, the reality bubble, submap, and
others. Types name dimension, origin and scale (`tripoint_abs_ms`), so a
wrong scale does not compile. The earlier research called it a good design
that fits squared's "no surprises".

**GridWorld:** a signed `Coord {x, y, z}` with no clamping; out of bounds
counts as solid.

## 3. Responsibilities

- Typed points for each scale and origin, CDDA's way.
- The scale ladder from tile to dimension, each step a fixed ratio up to
  the world, and a link (not a ratio) above it: a world sits at a place in
  a solar system, a solar system in a galaxy, a galaxy in a dimension.
- Explicit conversions only.

It must never convert implicitly, or wrap or clamp without saying so.
Planet and moon surfaces wrap east to west and stop at the poles (Jesse,
2026-12-22: "A cylinder but treat the poles as edges."), so a surface
grid says which axis wraps, and distance and neighbour functions use it.

## 4. Data

Proposal for the ladder (to confirm in Sprint 2 against RAM and map
generation):

| Scale | Size | Notes |
| --- | --- | --- |
| Tile | 1 m | one square |
| Chunk | 16 × 16 tiles (Jesse, 2026-12-22) | storage and generation unit (CDDA's submap is 12) |
| Block | 4 × 4 chunks (64 m) | map generation unit (CDDA's overmap terrain is 24 m) |
| Region | 64 × 64 blocks (4 km) | the world map's page (CDDA's overmap) |
| World | a finite count of regions | Jesse's finite planet made on demand |
| System, galaxy, dimension | linked records | single-level square maps of their own |

z: signed 8-bit levels, the range set per world (a ship interior needs a
few, a planet surface more).

Powers of two make conversions shifts; the cost is breaking CDDA's 24 m
habit, which matters only if CDDA maps are ever imported (not planned).

## 5. Inputs and outputs

Gives: point types, conversions, distance on the square grid (Chebyshev
for movement, Euclidean for sight and sound, chosen per use), neighbours
(4, 8, and up and down).

## 6. Equivalence classes and transitions

Origins: absolute, bubble-relative, chunk-relative. Scales as above. A
point changes scale or origin only through a named conversion.

## 7. Boundaries

Used by every spatial system (3, 4, 5, 13, 14, 20, 27, 28). Owns no
world state.

## 8. How the editor controls it

Nothing to edit; the editor shows coordinates in every scale for the tile
under the cursor.

## 9. Tests that prove it

- Mixing scales does not compile (a compile-fail test).
- Every conversion round-trips where it should, and floors correctly for
  negative coordinates.
- Distance and neighbour functions on table cases.

Jesse, 2026-12-22: the first slice is the colony's star system, and "we
need to make sure the map system can handle dramatically different
scales before we bake a bunch of stuff in." He considered 1 m
"voxel" tiles, the same size on every axis, in a z-level tile engine (not
true 3D), then chose storey cells: "Yes, storey cells". Every cell is
1 m by 1 m by one storey (about 3 m), so every cell has the same volume,
and one z-level is one storey. Research in
`docs/research/first-slice-and-tiles.md`.

**Nested grids** (from Space Engineers and Teardown in that research):
every map is a grid with one cell size; a grid sits in a parent map at a
position and a facing. A star system map (coarse cells), a planet surface
(1 m), the station and each ship (their own 1 m grids, moving through the
system map) are all grids. Coordinates carry which grid they belong to.

## 10. Proposal

CDDA's typed design, with a power-of-two ladder and per-world z ranges;
nested grids for scales and for things that move (ships, stations); and
storey cells (1 m by 1 m by one storey, one z-level a storey), as Jesse
chose. The
multi-scale model is specified early, before Sprint 2's core, as Jesse
asked.

## 11. Open questions

1. Settled 2026-12-22, his words "16 by 16": a chunk is 16 by 16 tiles,
   so a block (4 by 4 chunks) is 64 m.
2. Settled 2026-12-22 by his Dec 22 words, not asked again: one tile is
   one metre in every world. He wrote of "having consistent size accross
   the representation space" (docs/research/first-slice-and-tiles.md), and
   storey cells keep that size everywhere; a universe does not set it.
3. Settled 2026-12-22: storey cells, 1 m by 1 m by one storey. The exact
   storey height (about 3 m) is left to the multi-scale map spec.

## 12. End goal and extension options

Needed: the typed points and ladder. Extension: more linked scales for
space (20).

## Sources

- Earlier research in this repo: `docs/research/sqgame.md` section 1.4.
- GridWorld README in this repo.

# Multi-scale map model

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept map model"), with
his two additions in sections 2 and 3, local space (section 2), and the
parts marked ours. Design notes 2, 3, 20 and 28.

Jesse, 2026-12-22: "we need to make sure the map system can handle
dramatically different scales before we bake a bunch of stuff in." This
spec says how one model holds a star system, a planet, a station and a
ship: grids nested in grids, storey cells, cell shapes and heights, and
the reality bubble. Sizes and conversions are in
[coordinates.md](coordinates.md).

## 1. Grids

Every map is a **grid** with one cell size (note 2, from Space Engineers
and Teardown). A grid record (kind `world`, [data-format.md](data-format.md)):

| Field | Meaning |
| --- | --- |
| `id` | the grid's record id |
| `grid_kind` | `surface`, `vessel` or `space` (section 2) |
| `cell_mm` | the side of one cell in millimetres: 1,000 for every tile grid (Jesse, 1 m everywhere) |
| `regions_x`, `regions_y` | size in regions (surface), or `cells_x`, `cells_y` for small grids |
| `z_min`, `z_max` | the levels it uses |
| `wraps_x` | `true` for planet and moon surfaces (Jesse, "A cylinder but treat the poles as edges.") |
| `default_cell` | what an empty, never-built cell holds (open air, vacuum, rock below ground) |
| `parent` | the grid it sits in, if any (section 3) |

At play time each grid also has a 32-bit **grid number** that is never
reused in a save, so a ship made in play has one too (ours, as note 7's
world ids).

## 2. Grid kinds

- **surface:** a planet or moon's ground, 1 m cells, wrapping east to
  west. Made region by region when needed, and only along routes for
  distant places (notes 4 and 27).
- **vessel:** a ship, station or vehicle interior, 1 m cells, small and
  bounded, and able to move inside its parent (Jesse's first slice: the
  colony's star system, its planet and the orbital station).
- **space:** a star system's map, with coarse cells (`cell_mm` set by the
  system, for example 1,000,000,000,000 mm, a million km). Bodies and vessels
  sit in it. Space uses z-levels too (Jesse, 2026-12-23: "i want space to
  use z levels as well."), so a space grid has a z range like any other
  grid. This is still a z-level tile engine, not true 3D (note 2), so it
  keeps his earlier choice (our reading).
- **local space:** a 1 m grid of open space, with z-levels, made around a
  vessel or station when the player character is near it, for
  spacewalks, debris, boarding and two ships meeting (Jesse, 2026-12-23,
  "Local space"). It works like the reality bubble: made when needed,
  placed in the space grid at the vessel's position, and folded away
  when the player character leaves, keeping what lasts (a wreck, a
  drifting body) as a stored chunk or a lasting difference (28). The
  coarse space grid is only for travel between places. A hull breach
  opens onto local space (section 3).

Galaxies and dimensions are not grids but linked records that list their
star systems (note 2), until space gets its full review (note 20).

## 3. Placing a grid in its parent

A child grid sits in its parent at a **position** (a cell of the parent)
and a **facing** (one of 8 headings, 45° each, as vehicles turn in note
9). A ship moving through a star system changes its position cell by cell,
with whole-number momentum (note 9). A station docked to a ship, or a
vehicle on a planet, is the same placing (ours).

A planet's surface is not placed cell by cell in the space grid: the
space grid holds the body, and the surface grid is linked to it (ours).

**Moving between grids** happens through a trigger with a move effect
(note 3's trigger layer: a shuttle hatch, a docking port, stairs to
another map), a boarding rule a vessel's data names, or **any opening in a
vessel's outer cells**. Breaking through a ship's hull works as in CDDA
(Jesse, 2026-12-23: "Breaking through thr hull on a space ship or digging
under a building should also work like in cdda."): when a hull cell is
broken, the opening joins the vessel to the grid outside it, so people,
items, air and fluids can pass through, and air leaks out as a field
(note 3). The engine makes that join itself; no author places a trigger
for it (ours). An entity is on exactly one grid at a time.

**Digging** works as in CDDA (Jesse, same message): digging down or under
a building changes cells on the same grid, level by level, so it needs no
crossing between grids.

## 4. Storey cells

Every cell on a tile grid is 1 m by 1 m by one storey (Jesse, 2026-12-22,
"Yes, storey cells").

- **Storey height:** 3,000 mm (note 2 left the exact height, "about 3 m",
  to this spec; ours).
- **Height steps:** a storey is 12 steps of 250 mm, so floor and top
  heights inside a cell are whole numbers from 0 to 12 (ours).
- **Volume:** a cell holds 3,000,000 ml (1 m × 1 m × 3 m). Its open volume
  for fluids and gas is the part its shape leaves open, worked out in
  whole millilitres (note 3).

## 5. Cells

The logical cell is GridWorld's 8 bytes, grown for furniture (note 3):

| Bits | Field |
| --- | --- |
| 16 | terrain integer id |
| 16 | furniture integer id (0 for none) |
| 16 | flags (start from the terrain's and furniture's, may change: open, seen) |
| 8 | state (intact, marked, damaged, broken, burnt; note 3) |
| 8 | light |

**Shapes live in the terrain record, not the cell** (ours, so the cell
stays 8 bytes): each terrain has a `shape` (full, half, ramp or stairs
facing north, east, south or west, low ceiling, or open) and its floor and
top heights in steps (section 4). A concrete ramp facing north is its own
terrain record, made with `copy-from` from the plain one.

Fields (fire, smoke, gas) and triggers sit in sparse layers beside the
cells, only where present (note 3). Entities are not in cells; system 7
keeps a per-tile index of them.

Stored chunks use palettes, so the 8-byte cell is the logical form and
disk use is about a byte a cell or less ([stored-chunks.md](stored-chunks.md)).

## 6. Land never made

A surface's cells exist only where something has made them: the reality
bubble's arrival, a route travelled on the ground, or a placed map (notes
4 and 27). A trip that doesn't cross the ground, like the shuttle from the
frontier fort to First Landing, makes nothing between its ends (Jesse,
2026-12-22: "the path from there to First Landing is irrelevant").

## 7. The reality bubble

- **Size:** CDDA's 132 by 132 tiles to start, measured on the phone in
  Sprint 4 (note 28, accepted). Rounded up to whole chunks it is 9 by 9
  chunks, 144 by 144 tiles, centred on the player character's chunk
  (ours).
- **Levels:** every level of the player character's grid.
- **Nested grids:** a vessel grid that touches the bubble is loaded whole
  (a ship is small), and a vessel the player character is on is always
  loaded.
- **Moving:** when the player character crosses into a new chunk, the
  bubble shifts one chunk row or column; chunks leaving it are written
  and dropped, chunks entering are read or made (note 28).

## 8. Tests

- A star system, a planet surface, a station and a ship load as four
  grids, with the station and ship placed in the system and the surface
  linked to the planet.
- An entity moves from the surface to the ship only through a trigger or
  an opening, and is on one grid before and after.
- Breaking a hull cell joins the ship to local space: air leaks out as a
  field, and an entity can step through onto a 1 m cell.
- Local space is made around a ship when the player character comes near,
  and two ships near each other share one local space.
- Digging down under a building lowers cells level by level on the same
  grid.
- A ship's position and facing change by whole cells and 45° steps.
- A ramp terrain's open volume and heights match its shape, in whole
  millilitres and steps.
- Walking a full lap east round a small wrapping test world returns to
  the starting tile.
- The bubble holds 81 chunks per level and shifts by one row as the
  player character crosses a chunk edge.

# Coordinate ladder

Version 1. Status: accepted 2026-12-23 (Jesse, "accept coordinates"),
including the parts marked ours. Design note 2.

The one table of sizes every spatial system uses, the point types, and the
exact conversions between scales. Which grid a point belongs to is in
[map-model.md](map-model.md).

## 1. Axes

- **x** grows east, **y** grows south (down the screen, as CDDA and
  top-down rendering have it), **z** grows up (ours, CDDA's convention).
- One tile is 1 m by 1 m in every world, and one z-level is one storey
  (Jesse, 2026-12-22: "Yes, storey cells", and one tile is 1 m
  everywhere). The storey's height is set in [map-model.md](map-model.md).

## 2. The ladder

| Scale | Size | Tiles per side | Shift | Source |
| --- | --- | --- | --- | --- |
| Tile | 1 m | 1 | 0 | Jesse |
| Chunk | 16 × 16 tiles | 16 | 4 | Jesse, "16 by 16" |
| Block | 4 × 4 chunks, 64 m | 64 | 6 | note 2 |
| Region | 64 × 64 blocks, about 4 km | 4,096 | 12 | note 2 |
| World | a whole number of regions on each side | per world | | note 4 |

Each step is a power of two, so converting is a shift (note 2). Above the
world, scales are links, not ratios: a world sits at a place in a star
system's grid, a star system in a galaxy, a galaxy in a dimension
([map-model.md](map-model.md)).

## 3. Point types

- A point holds `x` and `y` as signed 32-bit integers and `z` as a signed
  8-bit integer.
- Every point type names its **scale** (tile, chunk, block, region) and
  its **origin**: `abs` (the grid's own origin), `bubble` (the reality
  bubble's corner) or `local` (inside the next scale up, so it runs from
  0 to n - 1). The scale and origin are part of the type, as in CDDA
  (`tile_abs`, `chunk_abs`, `tile_local`), so code that mixes scales does
  not compile (note 2).
- A 32-bit tile coordinate reaches about 2.1 million km from the origin,
  more than any planet needs.
- `z` runs from -128 to 127, and each grid sets the range it uses (a ship
  needs a few levels, a planet more; note 2).

## 4. Conversions

Only named functions convert (note 2). They are exact:

- **Coarser:** `chunk = tile >> 4`, `block = tile >> 6`,
  `region = tile >> 12`. An arithmetic shift rounds toward minus infinity,
  so tile -1 is in chunk -1, as the rounding rule in
  [data-format.md](data-format.md) says.
- **Local part:** `tile_local = tile & 15` within its chunk, always 0 to
  15, also for negative tiles.
- **Finer:** `tile = (chunk << 4) + tile_local`.
- `z` is the same at every scale: a chunk, block or region spans every
  level of its grid.

## 5. Wrapping and edges

A planet or moon surface wraps east to west and has hard edges at the
poles (Jesse, 2026-12-22: "A cylinder but treat the poles as edges."). So
a surface grid with width `W` tiles:

- **x wraps:** every stored or compared x is first brought into
  `0 .. W - 1` with floor modulo. The east-west difference between two
  points is the shorter way round: `dx = (x2 - x1) mod W`, and if
  `dx > W / 2` then `dx = dx - W`.
- **y stops:** y outside `0 .. H - 1` is off the map. Off the map counts as
  solid and unseen, as in GridWorld (ours).
- Other grids (a ship, a station, a star system) don't wrap; each grid's
  record says whether it wraps ([map-model.md](map-model.md)).

## 6. Distance and neighbours

- **Movement:** Chebyshev distance, `max(|dx|, |dy|)` (a diagonal step is
  one step, as CDDA counts it), plus `|dz|` for levels.
- **Sight and sound:** distance squared in millimetres, compared without a
  square root, in 64 bits (ample for anything within sight); when a
  length is needed, an integer square root. A level counts as one
  storey's height (ours).
- **Neighbours:** 4 (the sides), 8 (sides and corners), and up and down.

Every distance uses the wrapped `dx` on a wrapping grid.

## 7. Tests

- Mixing scales or origins does not compile (a compile-fail test; note 2).
- Every conversion round-trips, and floors correctly for negative
  coordinates, on table cases (note 2).
- On a wrapping grid, the two tiles at the east and west edges are
  neighbours, and the distance between them is 1.
- Distance and neighbour functions on table cases (note 2).

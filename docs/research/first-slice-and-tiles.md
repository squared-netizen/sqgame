# The first slice, large entities and 1 m tiles (2026-12-22)

> Jesse's answer of 2026-12-22 to how much space the first game needs
> (colony world only, the colony's star system, or full space), kept word
> for word, then research on the two map questions it raises.

## His words

```text
There is also going to be pychic powers, and i think we can get some of the mechanics down with cybernetics which will be in this first slice. Pychic powers also comes later however.

Star system. we need to make sure the map system can handle dramatically different scales before we bake a bunch of stuff in. 

speaking of maps. The tile grid needs to be able to handle entities larger than a single square like tabletop games do. and i was thinking 1m "voxal" tiles. not true 3d but having consistent size accross the representation space. however i dont know if that is reasonable. inwas fuguring slope would be easier if each tile has the same volume. but idont know. the code representation of the space doesnt have to exactly match the logical.
```

## What it decides

- **The first slice is the colony's star system:** the planet, its moons
  and the orbital station, with travel between them.
- **Multi-scale maps come early:** the map system must handle very
  different scales (a 1 m tile, a ship, a planet, a star system) before
  much else is built on it.
- **Psychic powers are a core system, later.** Cybernetics are in the
  first slice and prove some of the same mechanics first.
- **Entities larger than one square,** as in tabletop games.
- **Settled later the same day: storey cells.** Not 1 m cubes. Cells are
  all the same size, 1 m by 1 m and one storey tall, so every cell keeps
  an even volume (see "Settled: storey cells" below).

## Research: tile and level sizes in other games

| Game | Tile across | Level height | Slopes | Source |
| --- | --- | --- | --- | --- |
| CDDA | about 1 m ("Roughly a meter square", a developer) | about a storey; "about 2m" (a forum regular, not official) | ramps between levels | forum threads below |
| Dwarf Fortress | about 2 m (the wiki: "approximately two meters long, two meters wide, and three meters high") | about 2.8 to 3 m | ramps: move diagonally up one level onto an adjacent wall's top | DF wiki: Tile, Ramp |
| Minecraft | 1 m cube | 1 m | stairs and half-height slabs; a player is 2 blocks tall | general knowledge |
| D&D 5e (tabletop) | 5 ft square | none on the grid | none | SRD |

So CDDA and Dwarf Fortress both use flat-ish squares with storey-high
levels, and both need special ramp rules to climb a level in one step.
Minecraft shows the cubic choice at scale: one size on every axis, people
two cells tall, slopes made of stairs and half blocks.

## Research: entities larger than one square

- **Tabletop (D&D 5e SRD):** a creature's space by size: Tiny 2½ ft,
  Small and Medium 5 ft (one square), Large 10 ft (2 by 2), Huge 15 ft
  (3 by 3), Gargantuan 20 ft or more. A creature can squeeze through a gap
  one size smaller, at a cost (double movement, disadvantage). It can move
  through a hostile's space only if two sizes apart.
- **Cogmind** (Josh Ge's article on multitile creatures): each cell holds
  a handle to the one entity; the entity keeps a reference cell (top left)
  and its footprint; squares, especially 2 by 2, are practical, other
  shapes bring rotation trouble; pathfinding plans the reference cell and
  checks the whole footprint fits; area effects must hit a big creature
  once, not once per cell; traps that fire per cell need the same care;
  in 3D, use the lowest level's top-left cell as the reference. His
  lessons: add multitile creatures early, because retrofitting is
  painful; make size matter in the rules; keep them few.
- **Clearance-based pathfinding** (Harabor and Botea, Hierarchical
  Annotated A*): annotate each cell with the largest agent that fits
  there, so agents of every size plan on one map. Named here from the
  author's page; the papers were not read for this note.
- **CDDA** has no multi-tile monsters (players have asked for them in
  forum threads); its vehicles are its only multi-tile things.

## Analysis: 1 m cubes against storey-high levels

| | 1 m cubes | 1 m squares, storey-high levels (CDDA) |
| --- | --- | --- |
| A person | 1 by 1 by 2 cells | 1 cell |
| A storey (about 3 m) | 3 levels | 1 level |
| Stairs and ramps | rise 1 m per tile (45°), plain movement | special rules to climb a whole storey in one step |
| Gentler slopes | need a cell shape (a half-height cell gives about 27°) | not representable |
| Sight and fire across levels | the same shadowcasting on every axis | special cases between levels |
| Large entities | footprints are already 3D (a mech 3 by 3 by 4) | height ignored |
| Bubble cells (132 by 132, same 42 m of height) | about 732,000 cells, 5.9 MB at 8 bytes | about 366,000 cells, 2.9 MB |

The RAM cost of cubes is about twice the cells for the same height
(storeys of 2 m) or three times (storeys of 3 m), and most of the extra
cells are air or solid rock, which store as one value per uniform chunk
layer (note 28). Rules get simpler, not harder: every axis is the same
metre, so movement, sight, falling, explosions and footprints need no
level special cases. Jesse's last point holds: storage can differ from
the logical grid, for example a column stored as runs of the same cell.

## Research: 3D voxel games

Jesse asked (2026-12-22): "look into 3d voxal based games and see how they
do it as well".

| Game | Cell size | How it stores the world | Slopes and shapes | Scales |
| --- | --- | --- | --- | --- |
| Minecraft | 1 m cube | 16 by 16 by 16 sections; each a palette: one value for a uniform section (no data at all), 4 to 8 bits per cell into a small palette, or direct ids; empty sections skipped; a height map per column | stairs and half slabs as block shapes; a player is 2 blocks tall | one grid |
| Vintage Story | 1 m cube | 32 by 32 by 32 chunks, a solid layer and a fluid layer per block, sparse maps for block entities and decor on block faces | chiselling carves a block into small voxels (general knowledge) | one grid |
| Roblox terrain (Arseny Kapoulkine's write-up) | coarse voxels | 2 bytes a voxel (material, 8-bit occupancy) in 32 by 32 by 32 chunks; on disk run-length encoded, up to 30 times smaller, a uniform chunk about 256 bytes; in memory rows of one material stored as one byte, 6 times smaller | occupancy gives smooth, sub-voxel slopes | one grid |
| Teardown | small voxels | every object its own voxel volume, 1 byte a voxel into a 256-colour palette, free to move and turn; a broken piece becomes a new object | diagonal surfaces come from objects placed at angles | objects over a coarse world volume |
| Space Engineers | blocks of 2.5 m (large grid) or 0.5 m (small grid) | each ship or station is its own grid that moves; the two sizes cannot be mixed on one grid; planets and asteroids are a separate voxel terrain | block shapes | grids inside a terrain world |
| Veloren | voxels | chunks split into sub-chunks with a default block plus exceptions; choosing each sub-chunk's most common block as its default cut chunk memory about 7 times | smooth-looking terrain | one world with sites |

Then (2026-12-22), word for word:

```text
Were not going to actually do 3d. for the scale we are working at its not tracktable. But the ideas could prove useful
```

So sqgame stays a z-level tile engine (squares in layers, no free 3D
geometry, physics or 3D rendering); these games are read only for ideas
that carry over. A 1 m "voxel" cell in his sense is a z-level tile whose
level is 1 m high, not a 3D engine.

What carries over to a turn-based tile engine:

1. **Cubic 1 m cells work at human scale.** Minecraft and Vintage Story
   are built on them; people are two cells tall; stairs and half blocks
   handle slopes without smooth geometry.
2. **Store chunks as palettes.** A uniform chunk is one value (Minecraft's
   single-valued sections, Veloren's default block), others a few bits a
   cell into a small palette. The 8-byte cell of GridWorld becomes the
   logical cell, and storage drops to about 1 byte a cell or less, which
   more than pays for the extra levels of 1 m cubes. This is Jesse's
   point that "the code representation of the space doesnt have to
   exactly match the logical".
3. **Nested grids for things that move and for scale.** Space Engineers
   and Teardown keep each ship or object as its own grid inside a world.
   For sqgame's star system: a coarse system map, a planet surface at
   1 m, and each ship and the station as its own 1 m grid, placed in its
   parent map with a position and a facing. One cell size per grid
   (Space Engineers' rule), different grids at different scales.
4. **Smooth occupancy (Roblox) suits real-time terrain,** not a turn-based
   grid where each cell must be clearly passable or not; cell shapes fit
   better.

## Proposal for review

1 m cubic cells on every axis, with a small set of cell shapes (full,
half-height, stairs and ramps facing four ways) for slopes, as Minecraft
does; footprints in whole cells on all three axes (tabletop sizes as the
default set); chunks stored as palettes with a single-value shortcut; and
nested grids for ships, stations and scales, each placed in its parent
map. The cell question is the one put to Jesse.

## Settled: storey cells

Asked whether levels are 1 m tall (1 m cubes), storey-high as in CDDA, or
1 m cubes that can be partly filled, Jesse wrote (2026-12-22):

```text
I like the idea of even volume, but is it actually the best choice?
```

The answer given to him: even volume does not need cubes, only cells that
are all the same size, and a 1 m by 1 m by storey-high cell gives that
too. 1 m tall levels cut every room into three layers on screen, make
every person two cells tall (so every agent is a multi-level entity, and
crouching, doors and climbing get harder), and give line of sight, shots
and falls about three times as many layers to check, on a phone. The
recommendation was uniform cells 1 m square and one storey tall (around
3 m), each with a shape (full, half, ramp, stairs, low ceiling) and its
height in whole-number steps inside the cell. He replied:

```text
Yes, storey cells
```

**Decision:**

- Every cell is 1 m by 1 m by one storey (about 3 m; the exact height is
  a specification detail). All cells are the same size, so each holds the
  same volume for fluids, gas and mass.
- One z-level is one storey, which is one layer on screen.
- A person fits in one cell.
- A cell has a shape (full, half, ramp, stairs, low ceiling) and a floor
  or top height in whole-number steps inside the cell, so slopes are made
  of shaped cells and stay integers.
- Not 1 m cubes, and not Roblox-style partial fill. The proposal above
  stands except for its cubic cells: palettes, footprints and nested
  grids carry over, with footprints counted in levels only for things
  taller than a storey.

## Sources

- [CDDA forum: how long is 1 tile](https://discourse.cataclysmdda.org/t/how-long-is-1-tile-in-the-game/2899).
- [CDDA forum: underground floor height](https://discourse.cataclysmdda.org/t/guru-meditation-request-underground-floor-height/15057).
- [Dwarf Fortress wiki: Tile](https://dwarffortresswiki.org/index.php/Tile) and [Ramp](https://dwarffortresswiki.org/index.php/Ramp).
- [D&D 5e SRD: movement and position](https://5e.d20srd.org/srd/combat/movementandPosition.htm).
- [Josh Ge, Developing multitile creatures in roguelikes](https://gamedeveloper.com/design/developing-multitile-creatures-in-roguelikes).
- [Daniel Harabor's pathfinding page](https://users.cecs.anu.edu.au/~dharabor/pathfinding.html).
- [Minecraft chunk format (wiki.vg)](https://wiki.vg/Chunk_Format); stairs, slabs and player height: general knowledge.
- [Vintage Story wiki: chunk data storage](https://wiki.vintagestory.at/index.php/Chunk_Data_Storage); chiselling: general knowledge.
- [Arseny Kapoulkine, Voxel terrain: storage](https://zeux.io/2017/03/27/voxel-terrain-storage/).
- [Steven Wittens, Teardown frame teardown](https://acko.net/blog/teardown-frame-teardown/).
- [Space Engineers (Wikipedia)](https://en.wikipedia.org/wiki/Space_Engineers) and [Space Engineers wiki: Blocks](https://spaceengineers.wiki.gg/wiki/Blocks).
- [This Week in Veloren 87](https://veloren.net/devblog-87).

## Settled: a planet's surface is a cylinder with edges at the poles

Asked what shape a planet's surface map is, for the colony world and its
moons (a cylinder wrapping east to west, a flat region with edges, or a
cube wrapped into a sphere), he answered (2026-12-22), word for word:

```text
A cylinder but treat the poles as edges.
```

So a planet or moon surface wraps east to west, and its north and south
ends are hard map edges. Generated chunks are stored rather than rebuilt
from a seed (settled from his Dec 20 words on reproducibility; he did not
object when told).

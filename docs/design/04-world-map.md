# 4. The world map and regions

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 4 in the plan's Sprint 1.

The coarse map of a whole world (CDDA's overmap): what kind of place each
block is, roads, rivers, cities and specials, generated region by region
as the player goes, within the world's finite area and global shape.

## 1. Jesse's vision

> The player should never run out of map, ever. If they keep going the map
> keeps generating, maybe with some rules like expected global shape, and
> system blocks. (question 5)

> Planets are finite but made on demand: a planet has a total surface area
> in squares, and squares are generated as they are needed, up to that
> number. (the plan's summary of his notes of 2026-12-18)

Top-down: a world's resources and hard limits (climate, average
temperature, water) shape its population, industry and the counts of
farms, power plants and factories; cities and communities are generated
from the counts.

## 2. What exists

**CDDA** (about 19,600 lines): overmaps of 180 by 180 overmap terrains,
generated when the player nears an edge; region settings set terrain
mix, forest, lake and swamp thresholds, city building mixes and weather
bases; overmap specials place multi-tile buildings; roads join cities.
CDDA's world is unbounded and has no global shape.

**Dwarf Fortress world generation:** fields of elevation, rainfall,
temperature, drainage, volcanism and savagery, each with a range and
variance, then rivers, lakes, minerals, vegetation and wildlife, then
civilisations and history. Weighted meshes shape how often each value
appears; rejection checks discard worlds that miss the requirements
(enough of each biome, peaks, river sources). Separate seeds for terrain,
history, names and creatures.

## 3. Responsibilities

- The world record: area in regions, shape, climate bands, resources,
  limits (system 28 reads them).
- **Fields first, places second:** coarse climate and terrain fields for
  the whole world, cheap enough to exist at once (a few numbers a
  region), then blocks generated region by region on demand.
- Place kinds per block (field, forest, town, factory, power plant, road)
  chosen to match the world's counts (28).
- Roads, rivers and travel networks (27 follows them).
- Fog: which regions and blocks the player has seen.

It must never generate tiles (5 does) or exceed the world's area.

## 4. Data

```text
World     id, dimension, area (regions), shape, seed, climate bands,
          resource totals, counts of facilities by kind (28)
Region    coarse fields (elevation, rainfall, temperature, drainage),
          generated or not, block kinds (64 × 64 bytes), networks
BlockKind data: what map generation makes there, how often, where it may go
```

A region's block kinds are 4 KB; a world of a million regions has its
fields in a few MB and generates block kinds only where visited.

## 5. Inputs and outputs

Reads world records and region settings (1); gives block kinds, networks
and fog; tells 5 what to make for a block; gives 27 the travel graph and 28
the counts.

## 6. Equivalence classes and transitions

Region state: fields only, blocks generated, partly seen, fully seen.
Transitions: the player or a route approaching generates blocks; seeing
reveals. Most of the land between known places is never generated
(Jesse, 2026-12-22: the frontier fort is hundreds of miles from First
Landing, and "most of the distance between them would not be even
created"); a highway may show only where it ends and begins.

## 7. Boundaries

2 (coordinates), 5 (tiles from block kinds), 27 (routes), 28 (counts and
levels), 20 (worlds in systems and galaxies).

## 8. How the editor controls it

World and region settings are forms; the editor previews the coarse fields
and a generated region; the debug console reveals the map.

## 9. Tests that prove it

Block counts in generated regions converge on the world's counts; no
region outside the area is ever made; roads connect every town to the
network; generating the same region twice is never needed (it is stored).

## 10. Proposal

World shape (Jesse, 2026-12-22): "A cylinder but treat the poles as
edges." A planet or moon surface wraps east to west; its north and south
ends are hard edges. Distances and neighbours wrap on the east-west axis
only.

Coarse fields for the whole world (Dwarf Fortress's idea, at low
resolution), block kinds generated region by region on demand (CDDA's
idea), constrained by the world's counts (Jesse's top-down idea).

## 11. Open questions

1. Settled 2026-12-22, his words "A cylinder but treat the poles as
   edges.": every planet and moon surface wraps east to west and has hard
   edges at the north and south poles.

## 12. End goal and extension options

Needed: world records, fields, on-demand regions, block kinds, networks,
fog. Extension: universes add block kinds and region settings; history
(22) marks sites on the map.

## Sources

- [CDDA region settings](https://docs.cataclysmdda.org/REGION_SETTINGS.html).
- [Dwarf Fortress wiki: advanced world generation](https://dwarffortresswiki.org/index.php/DF2014:Advanced_world_generation).

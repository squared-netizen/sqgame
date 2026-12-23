# Stored chunk and difference format

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept chunk format"),
including the parts marked ours. Design notes 3, 15 and 28.

How a chunk of tiles is kept on disk once it is made, and how the
player's lasting changes are kept when a place scales up. Disk use rests
on this format.

## 1. The rule

Generated chunks are stored the first time they are made, compressed, and
kept (note 28, settled by Jesse's Dec 20 words: "I am not going to go to
great lengths to make the game reproduceable"). They are never made again
from a seed. So a chunk's tiles on disk are always its current tiles, and
changes to tiles are written into the chunk itself.

## 2. A stored chunk

A chunk is 16 by 16 tiles on every level of its grid (Jesse, "16 by
16"). It is stored as one **section** per level that holds anything other
than the grid's default cell; a level with nothing is not stored (ours).

```text
Chunk     grid number, chunk x, chunk y, turn it was made,
          the layout it was made from (map generation, note 5),
          sections, field list, trigger list
Section   level z, palette, indexes
```

**Palette** (Minecraft's sections, Veloren's default block; note 3):

- The palette lists each distinct 8-byte cell the section uses
  ([map-model.md](map-model.md)), with terrain and furniture as places in
  the file's string palette ([save-format.md](save-format.md)).
- **One entry:** the section is uniform and stores no indexes.
- **2 to 224 entries:** 256 indexes of 1, 2, 4 or 8 bits each, the
  smallest that fits.
- **More than 224:** 256 full cells, no palette. A level has only 256
  cells, so it never has more than 256 distinct ones; past 224 a palette
  and 8-bit indexes would cost more than the cells themselves (fixed
  2026-12-23, when Sprint 2 built it).

**Fields and triggers** follow as lists, only where present: fields as
(tile, kind, intensity, age), triggers as note 3 lists them. Entities are
not in chunks; they're in the entity files of the same save region
([save-format.md](save-format.md)).

sqcart then compresses the save-region entry with zstd when it packs the
save ([save-format.md](save-format.md)).

## 3. Size

- A uniform level costs a few bytes; an empty level costs nothing.
- A mixed level costs at most 256 bytes of indexes plus its palette, so a
  stored cell is about a byte or less before compression (note 3).
- The estimate to check in Sprint 2 is about 1 MB a square kilometre per
  surface level after compression, so the 20 GB cap holds roughly 20,000
  square kilometres visited (note 28).

## 4. Lasting differences

When the player leaves and a place scales up, its detail folds into the
level record's counts and stocks (note 28). The tiles stay on disk
(section 1), but what the counts must remember of the player's acts is
kept as **lasting differences** on the level record (note 28):

```text
Difference   place id, what changed (a count by template, a stock by
             material, a facility by process), the integer change,
             the history event that caused it (note 22)
```

- A difference is applied every time the place reduces again, so a
  factory the player burnt stays burnt, and the count of factories stays
  one lower (note 28: "Differences last").
- A difference points to its cause in history, so the player can uncover
  why (note 31).
- Differences are part of the level records' state file
  ([save-format.md](save-format.md)).

## 5. Tests

- A chunk round-trips through the palette and compression unchanged
  (note 3).
- A uniform level stores no indexes; an empty level isn't stored.
- A level using 3 distinct cells stores 2-bit indexes; one whose 256
  cells all differ stores full cells.
- Break a wall, leave, let the region scale up, come back: the wall is
  still broken and the region's counts still show it (note 28).
- Disk use for a measured area matches the estimate in section 3, or the
  estimate is corrected.

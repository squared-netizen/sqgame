# Sprint 4: decisions we made

Jesse started Sprint 4 on 2026-12-23 ("Start Sprint 4"). These are the
gaps the five Sprint 4 specs left, and what we chose. **Every line here is
ours, not Jesse's**, unless it quotes him; each is for his review and can
be changed in play.

## Walking

1. **Diagonal steps alternate** (Jesse, 2026-12-23: "diagonals cost more",
   "after the first square", "like a tabletop", then "sorry do
   alternating"): the first diagonal of a walk costs as a straight step,
   the next double, and so on. Ours: straight steps in between keep the
   count; any other act, or a turn in which the being took no step, ends
   the walk and resets it. The count is one flag on the being, saved with
   it.

## Sight, memory and the view

2. **Shots keep their Bresenham line.** Shadowcasting is symmetric, and in
   a room of pillars it sees about 4% more pairs of cells than a clear
   Bresenham line joins (sight_test measures it: 960 per mille agree).
   So a being can now and then see a target its shot's straight line
   can't reach. The spec's test "matches `Game::line` for every visible
   cell" holds in open rooms, and is checked there; making shots follow
   sight lines is left for later.
3. **Daylight.** The map's light byte is a cell's own light. On a surface
   grid at or above level 0 the sky adds daylight by the clock: lit from
   6:00 to 18:00, dim the hour either side, dark at night. Vessels and
   cellars have none.
4. **Night vision** is 1 cell for every species until a species field
   for it comes (bubble-view.md's own default).
5. **A remembered cell is six bytes**: terrain, furniture and the top
   item's kind. The spec listed connection masks too (which made seven).
   Joins are worked out when the view is built, from remembered
   neighbours, so memory doesn't keep them.
6. **Memory files** are a plain list of pages per region (a kilometre
   square), not palette-packed: the save's own packing compresses them.
7. **The snapshot's own parts** (bubble-view.md gave the cell and entity
   layouts): an entity line says whether it draws a species or an item;
   an item line is 12 bytes, an event 32, the HUD block 64 and a log line
   16. Moves are found by comparing where each seen being stood in the
   last view. Doors opening and closing show as the cell changing; noise
   events wait for a sound system.
8. **A being's health band**: 0 above 75% of its HP, 1 above 50%, 2 above
   25%, 3 above none, 4 down or dead.

## Data

9. **Walls join** through a new `connect_group` field on terrain and
   furniture (tileset.md, section 4), and both get a `color` for their
   glyph when no sprite draws them.
10. **The test compound is data**: a new record kind, `site`, builds a
    place from rows of symbols per level with a palette, and places the
    player character, beings and items. A campaign's site marked `start`
    is where New game begins. The compound is a walled yard of 32 by 20
    cells with a building of three storeys and a two-level cellar, a
    hostile hound in the yard and a few weapons and tools, outside the
    frontier fort on the colony world. Wooden doors and "top of the
    stairs" were added to the test universe for it.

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

## The loop

11. **One turn, paused at the player character.** The queue runs in its
    usual order; when it reaches the player character with points left,
    the game stops and waits, mid-turn, and nothing else moves until an
    act comes. The rest of the queue runs after the player character's
    points are spent (or it waits).
12. **Stairs for the player character.** A step onto stairs goes on up a
    storey, and a step onto the top of a stairwell (a cell whose level
    below is stairs) goes on down, as verbs.md says. If the step left no
    points for the climb, the climb happens at the next chance. Other
    beings still climb only with an explicit up or down until their
    routes know stairs.
13. **Routes** are A* over cells the player character has seen or
    remembers, on its own level: a straight step counts 2 and a diagonal
    3 (the alternating rule's average), times the cell's cost. Closed
    doors are not walked through. A route never steps onto stairs or a
    stairwell's top unless that is where it ends. A tap on a being walks
    to the nearest known cell beside it.
14. **Interruptions** are checked at the end of each turn of a walk, a
    rest or a long act, a hostile coming into sight first, then damage
    taken. Noise waits for a sound system. A step whose cell became
    blocked, or whose cost changed, stops the walk.
15. **Rest** waits a turn at a time for up to 10 minutes (600 turns), and
    stops for the same interruptions.
16. **A new game starts at 8:00 on the first day.**
17. **What a save carries beyond the map**: every entity (Sprint 3's byte
    stream) as `entities/store.bin`, and the session's own state (the
    clock, the random stream, the player character's world id and
    damaged cells) as `entities/game.bin`. Vessels' air is worked out
    again after a load, since the Sprint 4 game has none. A save is
    checked against the installed cartridges by opening it as a
    cartridge and asking for its load order (save-format.md, section 6);
    a refusal names the cartridge and both versions.

## Tilesets

18. **The CDDA tilesets moved** from the package's shipped assets to
    `dev/tilesets/`, outside the cartridge's tree, so no game made with the
    package carries them. `tools/cdda_tileset.lua` converts one into this
    format with only the sprites `dev/cdda-map.json` names (37 for the test
    universe, one 512 by 480 page), repacked from CDDA's 14,272-pixel-tall
    sheets onto pages of at most 2048, with a CC BY-SA notice beside them.
    The debug player bundles `dev/tiles/ultica/`; a release build refuses
    any folder holding that notice.
19. **The index is a file of its own**, `tilesets/<id>/tileset.json`, read
    by `sqgame.tileset` with its own checks. The record of kind `tileset`
    names it (its cell size, its folder, and `debug_only`). The record
    schemas have no maps, and a clip list is keyed by its name.
20. **Joins turn counter-clockwise**, as CDDA's multitiles do: the base edge
    runs north to south, the base corner joins south and east, the base
    end joins south and the base T misses north. The converter writes
    CDDA's per-turn images as `masks` (sixteen), so the renderer never
    turns a sprite for the dev art.
21. **Facings** are a list, `facing_images`, clockwise from north, beside
    `facings`.
22. **The copy-from step of the fallbacks waits**: a loaded record doesn't
    keep its parent's id. `looks_like` covers the same need.
23. **Species and items have no glyph fields yet**, so without a sprite
    they reach the magenta square in the debug build (the test lists them:
    the drone, the grazer, vehicle parts and a few items).

## Input and actions

24. **Actions.** A binding names an action from a fixed table of 36: the
    verbs (with what each takes), the session's own (`interact`, `rest`,
    `toggle_run`), the screens (inventory, map, log, the sheets, the
    console, save, Settings, the Action pane, the pause menu, the two mode
    switches) and two named for later (`use`, `activate`), which are
    refused with a reason rather than unknown. `interact` opens a closed
    door beside the player character or closes an open one, else picks up
    what is on the ground here or beside.
25. **An act that needs a whole turn's points** (opening a door costs 100)
    when fewer are left is not refused: the turn ends there and the act
    runs first in the next. The points left would be lost anyway with no
    carry over, and it matches decision 28 for minds. The answer says it
    was queued.
26. **Swipe side.** When a swipe's own direction is unbound, the
    neighbour it leans toward is tried first (the cross product with the
    sector's centre says which side), then the other.
27. **The test universe's bindings**: explore and fight, with the sketch's
    defaults on key 1 and key 3 (hud.md) and the rest filled from the
    verb table; the Settings key's swipes are save, console, map and log,
    the Action pane key's are the mode switches and the two sheets.

## Commands

28. **Compiled out by a define.** `sqgame.commands` is empty unless
    `SQGAME_CONSOLE` is defined; the package's build defines it for a debug
    build (`sqmake --debug`) and the engine's tests, so a release build
    links no command, registry or console code of sqgame's.
29. **The sixteen Sprint 4 commands**: spawn, give, teleport, kill, heal,
    set, time, time_set, time_step, reveal, fov, inspect, mind, god, stats
    and save. A spawned being is of faction 2 (hostile to the player
    character). `fov` reports what a being sees as text for now; drawing
    it on the map is an extension. `inspect` takes a being or a cell.
    `mind` turns decision tracing on. `god` is a flag on the game that the
    damage step reads: the player character takes no damage from hits
    (a bleed already running still drains).
30. **Ids may be short**: `spawn hound` finds `universe.colony:hound` when
    only one cartridge has that id; completion offers full ids.
31. **The declarations for sqIDE** are JSON (`sqgame-commands`, version 1):
    each command's name, system, help, form and arguments.

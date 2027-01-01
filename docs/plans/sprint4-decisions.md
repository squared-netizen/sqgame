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
    any folder holding that notice. (Replaced by decision 49: the art is no
    longer in the repo.)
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

## The player app

32. **The app is a workspace of its own, `player/`**, made from squared's
    Android template (0.11.0), beside the package cartridge rather than in
    it (player-app.md said "a new `sq_app` in the sqgame cartridge"): a
    package's tree goes into every workspace that takes it in, and the
    player is not part of what games carry. It builds the engine from
    `../cartridge/tree` through `sq/build/package_sqgame.lua`, so the phone
    always runs this checkout's engine.
33. **Screens are C++ screens**, written with squared's `LayoutWriter`, not
    layout files: the build needs no sqgui-gen. Campaigns restyling the
    screens through layout files waits for that extension.
34. **One custom widget draws the map and the HUD** and reads every
    gesture, with the sizes of hud.md, section 1, in code. The HUD layout
    as a universe's layout file waits; the bindings are data already.
35. **Three snapshots**: `sqgame.view` (bubble-view.md), `sqgame.info`
    (text: the menu lists, the log, the keys' labels, the inspect pane,
    the route, the target being chosen, the sheets) and `sqgame.names` (each
    record's full id, glyph, colour and name by number, for the tileset).
    The model writes the log's words, since it holds the records; the
    view's log entries stay in the snapshot for a later renderer.
36. **Inspect runs on the model thread**: a tap is a telegram, and the
    model answers with the cell's things and the route. The UI never reads
    the catalog (hud.md said the UI reads records read-only; a new game
    rebuilds the catalog on the model's thread, so the UI keeps out).
37. **The minimap and the Map tab draw the view's window**, not the whole
    map memory: the `sqgame.map` snapshot (bubble-view.md, section 5)
    waits.
38. **An activity runs a turn every 60 ms** on the model's tick, so a walk
    is seen step by step; the model never waits on the UI either way.
39. **The model resolves gestures**: the UI sends a key and a direction,
    the model reads the binding set and acts. The Settings and Action pane
    keys' taps open their menus on the UI side; their swipes go to the
    model. The Action pane is a drawer listing the mode's actions; a tap
    does one.
40. **Saving is written and committed at the boundary** on the model's
    thread (about 3 ms in session_test), not by the background packer. A
    new game saves at once, so Continue finds it. One slot a campaign,
    `save.<campaign id>`, with a `.turn` note beside it for the Load list's
    game date.
41. **Back on Play**: squared gives Back to the Stage, which pops Play; the
    menu screen under it sees the game still running and brings Play back
    with the pause menu open. A widget changes screens after the frame
    (`after_next_frame`), never inside its own `act()`.
42. **Crash logs**: the debug build's Console keeps `crash.txt` beside the
    app's files (the template's); the release build installs squared's
    crash-file handler into `crash/`. Export crash logs copies both.
43. **The dev art in the debug build** is copied from `dev/tiles/ultica/`
    into `sq_app/assets/dev/ultica/` as the build file runs. sqmake cannot
    delete, so a release build refuses to build while the CC BY-SA notice
    is in the assets, and says to remove the folder.
44. **The release build is `-O3`**, given in `app.flags` after the
    template's `-O2`. LTO is not used: the template has none, and modules
    with LTO are untested with the phone's toolchain.
45. **Settings** add a Game section: Left-handed HUD, Animations (full,
    reduced, off) and Export crash logs. Rebinding keys in Settings, the
    animation speed, the texture budget, the autosave interval and a 30
    frames a second setting wait.
46. **Joined sprites draw unturned**: the dev art carries all sixteen
    masks; a tileset with only the six forms will need the turn, which
    squared's painter does not draw yet.
47. **Tweens**: a being that moved a cell or two slides for 100 ms; shots
    and hits flashing wait.
48. **Motif dark by default**: the player starts in squared's Motif dark
    look (Settings, `set_default_look`), not squared's purple dark look;
    the HUD's own panels are dark greys that match it. Settings > Look
    still offers the others. The app adds squared's Settings screen
    itself, as squared's Settings registers only its view (PR 191).
    (2027-01-01: squared's `start_settings` makes all of it, the same cards
    as every squared app's after the Game card; the game still starts in
    Bunker, decision 60. squared's docs/plans/shared-settings.md.)
49. **No CDDA art in the repo** (Jesse, 2026-12-23: "Just sqgame, do
    both"): `dev/tilesets/`, `dev/tiles/`, `tools/compose.lua`,
    `tools/tilesets.lua` and `tools/cdda_tileset.lua` are removed going
    forward (history kept), and LICENSE is plain MIT. `tools/dev_tiles.lua`,
    written fresh from this spec, fetches CDDA-Tilesets at commit 967a92b0
    (gfx/UltimateCataclysm only, a partial sparse clone into
    `build/cdda-tilesets/`) or reads a checkout on the device, and packs the
    37 sprites `dev/cdda-map.json` names into `dev/tiles/ultica/`, which git
    ignores. It reads CDDA's loose sources (PNGs and small JSON entries),
    not composed sheets, so nothing of compose.py is needed. `sqmake
    dev-tiles` in `player/` runs it; without the art the debug build draws
    glyphs and tileset_test skips its art checks.
50. **Join forms by where the piece sits**: a multitile's form names its
    place in a shape (`end_piece_n` is a line's north end, so it joins
    south; `corner_nw` is a box's north-west corner, joining east and
    south; `t_connection_n` sits on a box's north side, joining east, south
    and west), matching decision 20's base forms. Checked against the art
    (a drawn room joins at every seam). The old converter's dev art had the
    east and west forms swapped (masks 2, 3, 7, 8, 12 and 13); the new art
    is right.
51. **Dev art and cartridges on the phone** (his first phone run): any
    build but the debug one empties the debug build's copy of the dev art
    in `sq_app/assets/dev/` (sqmake can't delete), instead of refusing to
    build, which had stopped `sqmake dev-tiles` too. The Import picker
    can't read Download: squared's file dialog reads paths, and an app
    without a storage permission can't see another app's files there.
    So `sqmake cartridges` pushes the test cartridges into the debug
    build's own files through the Console (`push`), where Import opens.
    Android's own picker (the spec's choice) needs squared to support
    it: a squared to-do.
52. **The pad is a pad as well as a button** (Jesse, 2026-12-23: "The
    directional pad should work like a button and a pad"): a press steps
    at once; sliding the finger (inside or past the pad) to a new
    direction steps that way at once and walks on; back in the centre it
    stops, with no wait on release.
53. **Attack and smash** (Jesse, same day: "i shouldnt target opponent
    outside attack range. and i should be allowed to target arbitrary
    object or tiles", "kind of like cdda's smash but with the weapon or
    unarmed natural weapons currently wielded"): attack offers only
    beings in reach on the player's storey, hostile ones first, then
    things on the ground and each cell around. One opponent in reach is
    attacked at once; otherwise the choice opens on the nearest opponent.
    A smash is the melee attack's damage at an ordinary hit's tier (a
    thing doesn't dodge) on the object, else the cell's furniture, else
    its terrain. Furniture's SDC is kept beside the cells' under the grid
    with its top bit set, so saves need no new section. Under damage.md's
    rule a pipe's 8 bash against wood's DR 1 does nothing, so wooden
    furniture holds for now; the test universe's furniture got a
    thickness so it has SDC at all. Tuned in play.
54. **Highlights keep to their storey**: a target on another storey at
    the same x and y is not drawn. The engine closes the doors at (11, 6)
    on all three storeys (session_test).
55. **Power attack** (Jesse, 2026-12-23: "a power attack, triple stamina
    cost for double damage. That way a pipe can eventually smash through a
    wood table and a kick, which should be 8, or double a puch can also
    eventually knock down a door. power kick."): `power_attack` is attack
    with the power maneuver, for beings and smashes alike; unarmed it uses
    the body's strongest natural attack. Humans have a kick (8 bash, 120
    points) after the fist. Bound on key 1's north-west in explore, its
    north-east in fight, and A on a keyboard. A pipe's power smash breaks
    the test table in about ten blows.
56. **Landscape, either way up** (Jesse, same message): the manifest locks
    to sensorLandscape. Portrait while typing waits on squared setting the
    orientation at run time.
57. **Melee never targets out of reach** (Jesse, same message: "i meant it
    should not"): as decision 53 built it.
58. **A release APK carries no dev folder** (his release APK listed empty
    files under `assets/dev/ultica`, decision 51's emptying): each build
    copies `sq_app/assets` into a folder of its own (`build/debug-assets`,
    `build/release-assets`) and packs that, through a new template
    setting `app.assets` (squared's Android template gets it too). Only
    the debug copy gets the dev art. apkpack checks the asset index
    against the packed folder, so extra files can't be added beside it;
    a folder per build is the way that keeps the index true. Release APK:
    4.6 MB (Dec 23), all of it the library.
59. **Pad, keys and log on squared's widgets; bigger cells** (his first
    play: "need a zoom level", "the directional pad should work like a
    button and a pad", "Message labels still suck"; and "use squareds
    widgets instead of rolling our own"): the pad is squared's `Joystick`
    in pad mode (eight directions, a step at once, a slide steps again,
    held it repeats each time the model is ready, a tap waits, a hold
    rests), the three swipe keys, Settings and the Action pane are
    squared's new `SwipeKey` (labels laid out so none overlaps, held it
    shows them all), and the log's last lines are a `SelectableText`
    (wrapped whole, hold to select and copy, a tap opens the log). Cells
    start at 48 logical units (24 before), and a pinch steps through 24,
    32, 48, 64 and 96. The rest of the HUD (bars, drawers, inspect pane)
    follows in the next steps of `player-ui-on-squared.md`.
60. **The game starts in Bunker** (Jesse, 2026-12-23: "I meant the game
    colors you chose. i like them. Very CDDA. I was thinking we use those.
    lots of dark colors, hard blacks, reds, maybe add some hard greens and
    blues. A dark clear palate"): squared's new look `look.bunker` (squared
    PR 280, plan in squared's `docs/design/looks/bunker`), made from the
    HUD's colours, replaces Motif dark as the look the player starts in.
61. **Drawers on squared's TabbedPane, tabs and Close along the bottom**
    (Jesse, 2026-12-23: "tabs and x button need to be along the bottom"):
    the character, social and action drawers are a squared `TabbedPane`
    (its tabs along the bottom) with a Close button beside the tabs at the
    bottom right, for one thumb. Text pages (log, stats, conditions,
    inventory) are `SelectableText`s in scroll panes, so every line is
    whole and can be copied; the Actions page is a button per binding; the
    Map page is still the game's own picture.
62. **The look pane on squared's Cards**: a tapped cell's things are a
    column of squared `Card`s in a scroll pane, each its name over its
    description, wrapped whole (no "..."), with Close at the top right.
    The small picture beside each thing (hud.md section 5, "light art") is
    squared's `Card::set_picture` (squared PR 281): the thing's map tile,
    or its glyph, for whatever the map draws (terrain, furniture and the
    rest the names table holds).
63. **The console on squared's tui** (Jesse, 2026-12-23: "roll our own in
    app console out of squared tui"): the debug build's console is a screen
    of its own: the Console's lines drawn into a `sq::tui::Screen` as large
    as the view holds (newest at the foot, long lines wrapped, warnings
    amber, errors red), shown by squared's new `sq::code::CellView` (squared
    PR 282) in JetBrains Mono NL (SIL OFL 1.1, as sqterm ships it, in the
    debug build's assets only), so its text follows the UI's zoom and a
    pinch, which is kept. A text field and Run take a command; Close at the
    foot goes back to play. The same commands run, and the bridge (`sqmake
    console`) is unchanged. sq.tui's sources come from the squared clone the
    build uses (`player/sq/build/package_squared_tui.lua`).


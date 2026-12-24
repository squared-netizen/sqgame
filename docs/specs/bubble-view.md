# The bubble view: sight, map memory and the published snapshot

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept bubble view"),
including the parts marked ours. Design notes 14, 17, 3, 28;
[map-model.md](map-model.md), [coordinates.md](coordinates.md). Parts
marked "ours" are our proposals. Research:
[../research/sprint4-tiles-rendering.md](../research/sprint4-tiles-rendering.md).

What the model gives the screen: what the player character sees, what it
remembers, and what happened this turn, as one block of bytes the
renderer draws from. The model never knows about pixels; the renderer
never reads the model's tables.

## 0. Jesse's words

- Fog of war on the map (world notes); "think Thief or Hitman" (stealth
  needs light and sight modelled well, 2026-12-20).
- Rendering "top down." (2026-12-22)
- Integers wherever they reasonably fit (2026-12-21).

## 1. Sight

- **Symmetric shadowcasting** (Albert Ford's), per level, in integers:
  slopes are fractions compared by cross-multiplying, so there is no
  floating point (ours). If A sees B's cell, B sees A's; sight lines agree
  with the Bresenham lines that shots already use (combat's `Game::line`).
- **Range:** the viewer's sight range from its body's senses, scaled by
  current Perception (note 14), and cut by light: a dark cell is seen
  only within the viewer's night vision range or when lit (ours: dark
  cells seen at 1 cell without night vision).
- **Levels:** the viewer's own level, plus levels below seen through open
  cells (an open shape, a hole, a stairwell), down to 4 levels (ours; CDDA
  draws 10, Dwarf Fortress 8; 4 keeps the phone's work small). Levels
  above are not drawn in Sprint 4.
- **Every viewer** uses the same function. The player character's is
  computed every turn; other beings' only when their mind or a check asks
  (ours, so 200 beings don't each cast every turn).

## 2. Map memory

- What the player character has seen stays on the map, drawn darker, as
  in CDDA.
- **Per cell remembered:** terrain id (16 bits), furniture id (16 bits),
  connection masks (8 bits: 4 for terrain, 4 for furniture), and the top
  item's kind id (16 bits, 0 for none). Six bytes, ours.
- **Stored** like chunks, per 16 by 16 chunk, only for chunks with a
  remembered cell, palette-packed as stored chunks are
  ([stored-chunks.md](stored-chunks.md)), in the save under
  `state/memory/<grid>/<rx>.<ry>.bin` (ours; the save format's `state/`
  folder).
- **Remembered, not current:** a door seen open stays open in memory
  until seen again. Creatures are never remembered (ours, CDDA's way).
- Memory belongs to the player character. A successor character (note 31,
  "Only as successor or with powers") starts with its own (ours).

## 3. Light

- The cell's light byte (map-model.md) is 0 to 255; four bands (note 14):
  dark 0 to 15, dim 16 to 63, lit 64 to 191, bright 192 to 255 (ours).
- The renderer tints each cell from its light through a 256-entry integer
  table, in the sprite batch's vertex colour (ours; no second atlas, as
  CDDA's pre-tinted copies would cost texture memory).
- Remembered cells draw with one fixed memory tint; each level below
  darkens by one step of eight (brightness × (8 − depth) / 8, ours).

## 4. The snapshot

The model publishes the view through squared's snapshot channel
(`TelegraphUi::snapshot`), key `"sqgame.view"`: whole, never half-written,
the newest always arriving (squared's `messaging.md`, Snapshots).

**When:** each time the model starts waiting for the player, and at the
end of every turn while an activity runs (ours).

**Layout**, little-endian, every field an integer (ours):

| Part | Holds |
| --- | --- |
| Header, 64 bytes | version, sequence, game turn, player character's world id, grid number, window origin (x, y, z), window width and height, levels below, counts of each part below, flags (in an activity, dead, a menu waiting) |
| Cells | width × height × (1 + levels below) cells, row by row from the top level down |
| Entities | each being, vehicle part sprite and large object in view |
| Items | the top item of each cell in view that has items, with a count |
| Events | what happened since the last snapshot (section 6) |
| HUD values | pools as current and full (HP, PDC, Stamina, Focus, Energy, Mana where the universe has it), action points left, debt, the turn's budget of action points (2026-12-24, for "Ap should be displayed"), the mode, compass facing, game date and time, the light gem's band |
| Log | new log lines since the last snapshot, as message ids and integer arguments; the UI writes the words |

**A cell, 8 bytes:**

| Bits | Field |
| --- | --- |
| 16 | terrain id |
| 16 | furniture id (0 for none) |
| 8 | connection masks (terrain 4, furniture 4: N, E, S, W) |
| 8 | field id (fire, smoke, gas; 0 for none) |
| 8 | light (0 to 255) |
| 8 | state: unseen, remembered or visible (2 bits); damaged, broken, burnt (3 bits); open (1 bit); a trigger the player character knows of (1 bit) |

**An entity, 24 bytes:** world id (64 bits), kind id (16), cell x, y, z
in the window (16 each), facing (8, eight headings), footprint size (8),
relation to the player character (8: self, ally, neutral, hostile), health
band (8, from the injury tiers), pose (8: standing, prone, crouched,
dead), animation clip (8).

- The model sends **record ids, never sprites**. The renderer maps ids to
  sprites through the tileset's index ([tileset.md](tileset.md)), so the
  model knows nothing of art, and a universe can change its art without
  touching rules (ours).
- **The window** is the screen's cells plus a margin of 4 on each side
  (ours), centred on the player character, whatever the zoom. Jesse's
  phone in landscape at 32 px a cell shows about 75 by 34 cells, so a
  window of about 83 by 42; with 4 levels below, about 140 KB of cells at
  most, about 0.5 MB for squared's three buffers.

## 5. The minimap and the full map

- The minimap and the full-screen map (HUD sketch) draw from map memory,
  one coloured pixel per cell by terrain kind (ours), not from the
  snapshot. The model publishes a second snapshot, `"sqgame.map"`, only
  when the map is opened or memory changes in the area shown (ours).

## 6. Events and animation

The snapshot carries what happened, not only the end state, so the view
can show it without asking the model (Hauberk's way).

| Event | Fields |
| --- | --- |
| moved | world id, from cell, to cell |
| attacked | attacker, target, verb, result band, injury tier |
| shot | shooter, from cell, to cell (where it stopped) |
| hit | target, damage type, injury tier |
| died | world id, cell |
| opened, closed | cell |
| noise | cell, volume band (heard but not seen) |
| text | log message id |

- **Tweens:** a moved being slides from its old cell over 100 ms (ours,
  Shattered Pixel Dungeon's `moveInterval`); a shot's line draws over
  100 ms; a hit flashes. Only what the player character can see moves;
  the rest is placed at once (Shattered Pixel Dungeon).
- **Never waiting:** the model does not wait for any of it. When new
  input or a new snapshot comes while effects play, they jump to their
  end (Brogue's fast-forward, ours).
- **Settings** (ours, from CDDA and DCSS): animations full, reduced (moves
  only) or off; a speed from 50% to 200%.

## 7. RAM

- Sight scratch for the player character: the window's cells, 1 byte
  each, about 17 KB with levels below.
- Map memory: 6 bytes a remembered cell, stored palette-packed; the bubble's
  9 by 9 chunks fully remembered are 81 × 256 × 6 bytes, about 120 KB
  unpacked a level.
- The snapshot's buffers: about 0.5 MB (section 4).

## 8. Tests

- Shadowcasting is symmetric on table maps (every pair of floor cells),
  sees past no wall corner, and matches `Game::line` for every visible
  cell.
- A floor blocks the level below; an open cell shows it; depth 5 is
  never sent.
- A dark cell beyond 1 is unseen without night vision and seen with it.
- Memory: a door seen open, then closed out of sight, is still open in
  memory until seen again; a creature leaves no memory.
- Memory survives a save and load exactly.
- The snapshot round-trips: written by the model, read by a test reader,
  every field the same.
- An event list for a fight matches the combat log, act for act.
- With the reader never reading, the model publishes on and never waits.

## 9. End goal and extension options

- **Needed:** fog of war, memory, light and levels below drawn from one
  integer snapshot the model never waits on.
- **Extension:** levels above (roofs cut away), coloured light, smooth
  light at cell corners, sound shown as rings, other viewers' fields of
  view in the debug console (note 14), the light gem drawn large for a
  thief campaign (note 18).

## 10. Versions

Version 1. The snapshot's header carries its version; a change that an
older renderer cannot read raises it.

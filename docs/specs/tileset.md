# Tileset and animation format

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept tileset"),
including the parts marked ours. Design note 17;
[data-format.md](data-format.md), [cartridges.md](cartridges.md). Parts
marked "ours" are our proposals. Research:
[../research/sprint4-tiles-rendering.md](../research/sprint4-tiles-rendering.md)
and the first research's tileset work ([../research/sqgame.md](../research/sqgame.md),
section 1.6).

How a universe's art is stored, found and loaded on a phone: pages of
sprites, an index from record ids to sprites, connections, fallbacks, and
animation. The renderer reads it; the sprite editor (Sprint 8) writes it;
universes share it.

## 0. Jesse's words

- Tilesets a phone can hold: pages of at most 2048 or 4096 pixels, loaded
  on demand (the plan's Should).
- "I like the idea of using sprite animations in the game, but i dont
  know how that would work with tweening" (Sprint 8 note; SpriteStudio as
  inspiration). Note 17 answered it: tweening moves and turns parts
  between keys, cell swaps change the image.
- Rendering "top down." (2026-12-22)

## 1. Where it lives

- A tileset is a record of kind `tileset` in a universe (or an add-on, or
  a campaign overriding it) with its files under `tilesets/<id>/` in the
  cartridge's tree (ours):

```text
tilesets/<id>/
  tileset.json      the record: cell size, pages, sprites (section 3)
  page-0.png ...    pages, each at most 2048 by 2048
  src/              loose sprites and their JSON, for the editor; not loaded by the player
```

- Merged by kind and id like every record ([data-format.md](data-format.md)):
  an add-on adds sprites to a universe's tileset, a campaign replaces some.
- **Licence:** sqgame's own content names no existing game and copies no
  art (the plan), and sqgame is MIT.
- **Art in Sprint 4** (Jesse, 2026-12-23: "CDDA tiles, dev only"):
  CDDA's UltimateCataclysm tiles (CC BY-SA 3.0) are used only in
  development builds, never in a release, and are never committed to sqgame
  (MIT). `tools/dev_tiles.lua` fetches them from CDDA-Tilesets at a pinned
  commit and packs the sprites the debug build needs into this format's
  record, in a folder git ignores (decision 49). A release build that finds
  a CC BY-SA sheet in its assets fails to build (ours).
- **Art for release** (Jesse, same message): "look for appropriately
  licensed tiles. Even if we have to hodgepodge them into sheets and maybe
  run some filter scripts we can do it. You know we'll save that for the
  tools sprints." So finding tiles under licences that fit MIT, packing
  them into sheets and evening out their look with filter scripts is
  tools-sprint work (Sprint 8), not Sprint 4's.

## 2. Pages

- **At most 2048 by 2048 pixels** (ours from Jesse's 2048 or 4096: 2048 is
  the largest size every OpenGL ES 3.0 phone must take).
- **RGBA8, uncompressed,** nearest filtering, no mipmaps (ours). ETC2 and
  ASTC blend colours in a block and would soften pixel art; a page is
  16 MiB on the GPU, and the PNG on disk is small.
- **Padding:** 2 pixels around each sprite, filled by repeating its edge
  (ours, libGDX's packer defaults), so no neighbour bleeds in.
- **Cell size:** one per tileset, in pixels, an integer; 32 by default
  (ours; a 2048 page then holds 4,096 cells).

## 3. The record

```json
{
  "kind": "tileset", "id": "colony_tiles", "version": 1,
  "cell": 32,
  "pages": ["page-0.png", "page-1.png"],
  "sprites": [
    { "id": "t_floor_metal", "for": ["terrain:floor_metal"],
      "image": [0, 0, 0, 32, 32] },
    { "id": "t_wall_hull", "for": ["terrain:wall_hull"],
      "connect": { "center": [0, 32, 0, 32, 32], "edge": [0, 64, 0, 32, 32],
                   "corner": [0, 96, 0, 32, 32], "t": [0, 128, 0, 32, 32],
                   "end": [0, 160, 0, 32, 32], "alone": [0, 192, 0, 32, 32] } },
    { "id": "f_crate", "for": ["furniture:crate"],
      "variants": [ { "weight": 3, "image": [0, 0, 32, 32, 32] },
                    { "weight": 1, "image": [0, 32, 32, 32, 32] } ] },
    { "id": "c_human", "for": ["species:human"],
      "facings": 8, "offset": [0, -8],
      "clips": { "idle": { "frames": [ { "image": [1, 0, 0, 32, 40], "ms": 500 },
                                       { "image": [1, 32, 0, 32, 40], "ms": 500 } ] } } }
  ],
  "looks_like": { "furniture:locker": "furniture:crate" },
  "glyphs": { "terrain:floor_metal": [".", "gray"] }
}
```

- **`image`** is `[page, x, y, width, height]` in pixels, all integers.
- **`for`** names the records the sprite draws, as `kind:id` (terrain,
  furniture, field, item, species, vehicle part, overlay, ui).
- **`art`** (optional): a small picture for the inspect pane
  ([hud.md](hud.md)), `[page, x, y, width, height]` at most 128 by 128
  pixels (Jesse, 2026-12-23: "we could even add light weight art assets
  to the pane"). Without it the pane draws the sprite larger.
- **`offset`** shifts the sprite in pixels from the cell's top left, so a
  tall sprite overhangs the cell above (CDDA's trees).
- **Large beings** (footprints, entity-model.md) have one sprite the size
  of their footprint, drawn from the reference cell (ours).
- **`variants`**: weighted choices. The choice is made from a hash of the
  cell's position, so a cell always shows the same variant and nothing
  flickers or uses chance (ours).
- **`facings`**: 1, 4 or 8. With 4 or 8 the sprite list holds that many
  images, clockwise from north (ours); with 1 the sprite is never turned.

## 4. Connections

Walls, pipes and fences join their neighbours (CDDA's multitile):

- Which neighbours join is game data: the terrain or furniture record's
  `connect_group` (ours, CDDA's `connect_groups`), not the tileset.
- The model sends a 4-bit mask per cell (N, E, S, W) in the snapshot
  ([bubble-view.md](bubble-view.md)), built only from cells the player
  character has seen or remembers.
- Six images cover the 16 masks with rotation, as CDDA does: `center` (all
  four), `t` (three), `corner` (two at a corner), `edge` (two opposite),
  `end` (one), `alone` (none). A tileset that wants all 16 gives
  `masks`, sixteen images indexed by mask (ours).
- The 47-tile blob (corners as well) is left for a later version
  (extension).

## 5. When a sprite is missing

In order (ours, from CDDA's `looks_like` and its glyph fallback):

1. the record's own sprite;
2. its `looks_like` in the tileset, followed at most 8 steps;
3. its `copy-from` parent's sprite (data-format.md inheritance);
4. a **glyph**: one character in a colour, drawn with squared's font, from
   `glyphs` or the record's own `symbol` and `color`;
5. a magenta square with the record's id in the debug build, so missing
   art is plain to see.

## 6. Animation

Two kinds, both on the screen's clock, never the model's turns (note 17):

- **Frames (version 1):** a clip is a list of images, each with a
  duration in whole milliseconds (Tiled's and Aseprite's unit). Clips are
  named; the engine asks for `idle`, `walk`, `attack`, `hit`, `die` and
  `use` (ours), and a missing clip falls back to `idle`, then to the still
  image. Each cell or being starts its loop at an offset from a hash of its
  position or world id, so a room of lights does not blink together (CDDA).
- **Parts (reserved for Sprint 8):** SpriteStudio's model: a clip has
  parts; each part has keys at whole milliseconds for position (pixels),
  rotation (hundredths of a degree), scale and opacity (per mille) and
  draw order; values between keys follow `step`, `linear` or `ease`
  (integer tables); a `cell` key swaps the part's image (an eye blinking).
  Version 1 readers ignore a clip with `parts`; the field is named now so
  the sprite editor's files keep loading.

Floating point is used only when a tween is drawn, inside the renderer
(the plan's rule allows it there).

## 7. Loading on the phone

- **The index** (the record, without pixels) is read whole when the
  universe loads: a few hundred KB for thousands of sprites (ours).
- **Pages load when a visible sprite needs one**, and the ones least
  recently drawn are dropped past the **texture budget**: 64 MiB by
  default (four pages), a setting (ours).
- On low memory, every page not drawn in the last frame is dropped.
- When Android takes the GL context away, pages come back from the
  cartridge through squared's texture recovery (`ReloadFromAsset`).
- No CPU copy of a page is kept after upload (ours).

## 8. Making a tileset

- Loose PNGs with a small JSON each in `src/`, packed into pages by a Lua
  tool (ours; `tools/dev_tiles.lua` packs CDDA's loose sources the same
  way for the dev art). The packer
  fills pages up to 2048, adds padding, and writes `tileset.json`.
- The sprite editor (Sprint 8) writes the same `src/` files and runs the
  same packer.

## 9. Tests

- Every record the universe can show resolves to a sprite, a fallback or
  a glyph; the debug build lists those that reach the magenta square.
- Every `image` lies inside its page; no page is over 2048.
- Each of the 16 masks draws the right image and rotation.
- A variant chosen for a cell is the same across frames, saves and loads.
- Walking a 2 km route keeps texture memory under the budget.
- A clip's frame at each time matches its durations; two lights in one
  room start at different frames.
- A clip with `parts` loads in version 1 and is drawn as its still image.

## 10. End goal and extension options

- **Needed:** one universe's art on the phone within budget, with walls
  that join, variants, simple frame animation and fallbacks.
- **Extension:** part animation (Sprint 8), the 47-tile blob, seasonal
  variants, 4096 pages on phones that take them, compressed pages for
  painted backgrounds, colour palettes swapped per faction.

## 11. Versions

Version 1. The record's `version` is the format's; a change an older
reader cannot read raises it.

# Research: tilesets, sprite animation and rendering for sqgame

Read 2026-12-23. Where a fetched page was a cached copy, its own retrieval date is noted. "Source code" means I read the file in the project's main branch on 2026-12-23. Anything marked **[general knowledge]** is not from a page read for this report.

Target: a turn-based, top-down 1 m tile engine on an Android phone with 2 GB RAM, OpenGL ES 3 (GL_MAX_TEXTURE_SIZE 2048), a libGDX-style sprite batch, a model thread that publishes snapshots, and a renderer running at display rate.

---

## 1. Tileset formats

### 1.1 CDDA (`tile_config.json` / `tile_info.json`)

Sources: CDDA doc/TILESET.md (https://docs.cataclysmdda.org/TILESET.html and https://raw.githubusercontent.com/CleverRaven/Cataclysm-DDA/master/doc/TILESET.md). Source code: `src/cata_tiles.cpp`, `src/cata_tiles.h`, `src/options.cpp`, `src/game_constants.h` (github.com/CleverRaven/Cataclysm-DDA, master).

- **Layout.** `tile_info` sets the default sprite `width`, `height`, `pixelscale` (default 1) and `iso`. A `tiles-new` array lists sheets, and each sheet has a `file` and a `tiles` array. In the authoring layout, each sheet directory is named `pngs_{root}_{w}x{h}`. Per-sheet overrides are `sprite_width`, `sprite_height`, `sprite_offset_x` and `sprite_offset_y`. The doc's example is a 64x80 tree sheet with offsets -16/-48, so tall sprites overhang the 32 px cell upward. Other per-sheet settings are `sprites_across` (default 16), `filler` (used only for ids no earlier sheet covers) and `fallback` (ASCII glyph sprites). `compose.py` builds the shipped sheets from loose PNGs, and `--palette` quantises them to 8bpp.
- **Entries.** Each entry has an `id` (one string or an array), `fg` and `bg`. Either can be one sprite, an array of 2 or 4 pre-rotated sprites, or a weighted list `{weight, sprite}` for random variants. Setting `rotates: true` lets the engine rotate the sprite.
- **Multitile / connections.** `multitile: true` plus `additional_tiles` with ids `center`, `corner`, `t_connection`, `edge`, `end_piece` and `unconnected` (`broken` and `open` exist as variants). The engine builds a **4-neighbour bitmask** (N/E/S/W, values 0-15) and maps it to one of those 6 sub-tiles plus a rotation, so 6 drawings cover all 16 cases (`get_rotation_and_subtile`, `get_tile_values`: `val += 1 << i`). Which neighbours count is game data, not tileset data: `connect_groups`, `connects_to` and `rotates_to` live on the terrain or furniture definition. Connections are computed from **known** neighbours (`get_known_connections`), so remembered walls connect to what the player has seen.
- **`looks_like`.** Not described in TILESET.md, but it is in the code. `find_tile_looks_like` follows an object's `looks_like` chain up to a jump limit until a tile exists, so a tileset can omit sprites for similar items, furniture or monsters. This is a cheap way to keep tilesets small.
- **Seasonal variants.** These use an id suffix: `_season_spring`, `_season_winter`, and so on.
- **Animated tiles.** The doc does not mention them, but the code has an `animated` flag (`cata_tiles.h`: `bool animated = false;`). In `cata_tiles.cpp`, the comment reads "idle animations run during the user's turn ... so we use system clock". The frame is `now_ms / 17` ("aiming roughly at the standard 60 frames per second"), plus a per-location random offset "so that everything does not blink at the same time". The weighted `fg` list is reused, and each weight means "the number of frames to show the tile for". So **timing is wall-clock in 1/60 s ticks, and weight is the duration in integer ticks**. The renderer records `has_animated_tiles_` so it knows whether it must keep redrawing.
- **Event animations.** Options `ANIMATIONS` (master switch), `ANIMATION_RAIN`, `ANIMATION_PROJECTILES`, `ANIMATION_SCT` (scrolling combat text) and `ANIMATION_DELAY` ("time to pause between animation frames in ms", 0-100, default 10), plus `BLINK_SPEED` (default 300 ms) and `FORCE_REDRAW`. Hardcoded animation sprite ids include `run_n` and `bash_complete`.

### 1.2 Tiled TSX

Sources: https://doc.mapeditor.org/en/stable/reference/tmx-map-format/ and https://doc.mapeditor.org/en/stable/manual/terrain/ (cached copy, retrieved 2026-12-23).

- **`<tileset>` attributes.** `tilewidth`, `tileheight`, `spacing`, `margin`, `tilecount`, `columns`, `objectalignment`, `tilerendersize` and `fillmode`. `<tileoffset x y>` shifts drawing, with positive y down. A `<tile>` can have `type`/`class`, `probability`, and, in image-collection sets, its own `<image>` and sub-rect.
- **Animation.** `<animation>` holds `<frame tileid duration>`, and duration is "How long (in milliseconds) this frame should be displayed before advancing to the next frame." Durations are per frame and integer milliseconds. Every instance of the tile on the map plays in sync, and the format has no phase offset.
- **Wang sets.** `<wangset>` holds `<wangcolor>` entries (up to 254) and `<wangtile tileid wangid>`. The wangid has 8 comma-separated colour indexes in the order top, top-right, right, bottom-right, bottom, bottom-left, left, top-left, and 0 means unset. The terrain manual gives the counts. A corner set with 2 terrains needs 16 tiles, and so does an edge set. A full mixed set needs 256 tiles, and the 47-tile **blob** is a reduced mixed set. Per the manual it can drop to 15 tiles when rotation is allowed. Probability multiplies the tile's own value by the terrain's value at each corner or side.

### 1.3 Blob / bitmask background

Source: Boris the Brave, "Classification of Tilesets", 2021-11-14, https://www.boristhebrave.com/2021/11/14/classification-of-tilesets/. Edge (16) and corner (16) sets each assign a power of 2 to each edge or corner, and the sum is the tile index. The blob uses edges and corners together, which gives 256 raw cases. The rule "a corner counts only if both adjacent edges are set" cuts these to 47 valid tiles. **[general knowledge]** In practice you take an 8-bit neighbour mask, clear each corner bit unless both adjacent edge bits are set, and then look the result up in a 256-entry table giving 47 indices. Pure integer work.

### 1.4 libGDX TexturePacker `.atlas`

Sources: https://libgdx.com/wiki/tools/texture-packer and the Spine atlas format page https://eu.esotericsoftware.com/spine-atlas-format, which says it "is based on the libgdx atlas format".

- **Defaults.** `maxWidth` and `maxHeight` are 1024 ("1024 is safe for all devices"). When images don't fit, the packer adds more **pages**. `pot` is true, `paddingX/Y` is 2, `edgePadding` is true, `duplicatePadding` is false, `bleed` is true with 2 iterations, `filterMin/Mag` is Nearest, `format` is RGBA8888, and `alias` is true, so identical images are packed once. `stripWhitespace` is off by default.
- **Animation frames.** A filename ending `_N` stores N as the region **index**, and `TextureAtlas` can return all regions with one name in index order. The atlas stores no frame durations.
- **Text format.** A page block holds the image name, `size`, `format`, `filter`, `repeat` and `pma`. Region blocks hold the name, `index` (default -1), `bounds` x,y,w,h, `offsets` (stripped whitespace and original size), `rotate`, and `split`/`pad` for ninepatches. Unknown keys are kept as name/value pairs. **[general knowledge]** Older libGDX versions wrote a different "legacy" layout (`xy:`, `size:`, `orig:`, `offset:` lines), and the packer has a legacy-output switch.
- **For sqgame.** Set `maxWidth/maxHeight` to 2048 to match the guaranteed GL limit. Keep Nearest filtering and padding of at least 2 with duplicate padding, which avoids bleeding at fractional camera offsets. Each extra page costs a texture bind and splits sprite-batch flushes.

### 1.5 Aseprite JSON export

Sources: https://www.aseprite.org/docs/cli/ (cached copy, retrieved 2026-12-22) and the aseprite-atlas typings at https://app.unpkg.com/aseprite-atlas@3.0.0/files/dist/types/Aseprite.d.ts (third-party, describes the real output).

- **CLI options.** `--data` writes JSON in `--format json-hash` (the default) or `json-array`. `--sheet-type` is horizontal, vertical, rows, columns or packed. `--list-tags`, `--list-layers` and `--list-slices` add `meta.frameTags`, `meta.layers` and `meta.slices`. `--split-layers`, `--split-tags` and `--trim` are also available.
- **Frame records.** Each frame has `frame` (rect in the sheet), `rotated`, `trimmed`, `spriteSourceSize`, `sourceSize` and **`duration` in integer ms per frame**.
- **Tags.** A tag has `name`, `from` and `to` (both inclusive) and `direction` (`forward`, `reverse` or `pingpong`). **[general knowledge]** Aseprite 1.3 adds `pingpong_reverse` and an optional `repeat` count.
- **Slices.** Slices have keyed bounds plus optional `center` (9-slice) and `pivot`, which is useful for anchor points such as a hand position.
- **Fit.** Aseprite is a frame-by-frame source. Its tags map naturally to named clips, but it has no part or bone hierarchy and no interpolation. SpriteStudio-style part animation would need its own format, with Aseprite or the atlas supplying the cells.

### 1.6 Summary of timing models

| Format | Duration unit | Per-frame? | Phase per instance |
|---|---|---|---|
| CDDA `animated` | 1/60 s ticks (wall clock) | yes (weight) | yes (location hash) |
| Tiled | ms | yes | no (global sync) |
| Aseprite | ms | yes | n/a (sprite asset) |
| libGDX atlas | none (index only) | — | — |

All of these are integers. A tick unit such as 1/60 s, or integer ms, fits the "integers where reasonable" rule.

---

## 2. Texture compression on Android GLES3

Sources: Android "Target texture compression formats" https://developer.android.com/guide/playcore/asset-delivery/texture-compression (cached copy retrieved 2026-12-20; the page says it was last updated 2026-11-13). Arm astc-encoder FormatOverview.md https://chromium.googlesource.com/external/github.com/ARM-software/astc-encoder/+/a1abaae60e75b3a69a089a8d7d708d8d78fc3e8e/Docs/FormatOverview.md. Khronos KTX 2.0 press release, 2021-04-20: https://www.khronos.org/news/press/khronos-ktx-2-0-textures-enable-compact-visually-rich-gltf-3d-assets.

- **ETC2** is "Supported by all devices that support OpenGL ES 3.0 and higher". Android's table puts ETC2 at >95% of Play devices and ASTC at >80%. The page calls ETC2 "a good choice for a default format".
- **ASTC.** Every block is 128 bits, and footprints run from 4x4 (8 bpp) to 12x12 (0.89 bpp), with 6x6 at 3.56 and 8x8 at 2.0. The LDR profile is "mandatory in OpenGL ES 3.2" and an extension (`KHR_texture_compression_astc_ldr`) on 3.0/3.1, so **a GLES 3.0 phone may lack it**.
- **ETC2 bit rates [general knowledge, GLES 3.0 spec].** RGB8 is 4 bpp, RGBA8 (with EAC alpha) is 8 bpp, and RGB8 with punch-through 1-bit alpha is 4 bpp.
- **Pixel art.** Both formats store a block as endpoint colours plus interpolation weights. Arm's description shows that larger ASTC blocks also interpolate the weight grid bilinearly. This is my inference from the Arm text, not a claim the page makes: hard 1-px edges and small exact palettes will smear or shift colour. **[general knowledge]** Pixel-art games usually ship uncompressed RGBA8888, or RGBA4444/RGB5_A1 for low-colour art, and keep the PNG for download size. Lossy GPU formats suit large painted backgrounds better than tiles and sprites.
- **KTX.** KTX is Khronos's container for GPU-ready textures (mip levels, format id). KTX 2.0 adds Basis Universal supercompression (ETC1S, and UASTC for higher quality) that is transcoded at load to whatever the device supports. These are useful only if sqgame ever ships compressed textures.
- **Memory math for a 2048x2048 page.**
  - RGBA8888: 2048 x 2048 x 4 = **16 MiB**, or about 21.3 MiB with mipmaps, though pixel art needs none.
  - RGBA4444 or RGB565: **8 MiB**.
  - ETC2 RGBA8 or ASTC 4x4: **4 MiB**.
  - ETC2 RGB or punch-through: **2 MiB**.
  - ASTC 8x8: **1 MiB**.
  - With 32 px tiles, a 2048 page holds 64x64 = **4,096 cells**. Four RGBA8888 pages cost 64 MiB, which is a meaningful share of the app's budget on a 2 GB device. **[general knowledge]** Android usually gives a foreground app a few hundred MB, and GL textures count against the process.
  - Avoid keeping a CPU-side copy of each page after upload, so the decoded Pixmap/PNG is freed.

---

## 3. Animating between discrete turns without blocking input

### 3.1 Shattered Pixel Dungeon
Source code: github.com/00-Evan/shattered-pixel-dungeon, `Actor.java`, `CharSprite.java`, `Char.java`, `Mob.java`, `GameScene.java`.
- The model runs on its own **"SHPD Actor Thread"**. `Actor.process()` picks the actor with the earliest `time`. Before that actor acts, the thread **waits only if that actor's own sprite is still moving** ("If it's character's turn to act, but its sprite is moving, wait till the movement is over"). `CharSprite.onComplete` then calls `notifyAll()`.
- A move becomes a `PosTweener` lasting `moveInterval` (default 0.1 s). `Char.moveSprite` animates only if the start or end cell is in the hero's FOV. Otherwise it calls `sprite.place(to)` instantly, so off-screen monsters cost no time.
- Visible attacks **block the model on the view**. `Mob.doAttack` starts `sprite.attack()` and returns false, and the hit is resolved in `onAttackComplete` when the animation ends. Unseen attacks resolve at once.
- The result is responsive enough for a dungeon crawler, but rules wait on animation. That conflicts with sqgame's "model never waits on the view" stance.

### 3.2 Hauberk (Bob Nystrom)
Sources: "A Turn-Based Game Loop", 2014-07-15, https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/. Source code: github.com/munificent/hauberk, `lib/src/engine/core/game.dart`, `lib/src/ui/panel/stage_panel.dart`, `lib/src/ui/game/game_screen.dart`.
- The article: "The engine only processes one 'step' of gameplay before returning control back to the UI". It defers visual effects to a later post.
- In the code, `Game.update()` runs actions and returns a `ProgressUpdateResult` carrying the **events** since the last call. It returns early when an action is not done ("it must be animating something"), when the hero acted, or when there are events. Monsters' steps are batched "in 'parallel'".
- The UI turns events into `Effect` objects, updates them each frame and draws them as overlays. The model is not held for them. A full redraw is requested only when there was progress, a live effect, or an animated tile. A TODO notes that redrawing everything for animated tiles is "pretty rough on CPU usage".
- This is the closest match to sqgame: the **model emits events, and the view plays them as decoration**.

### 3.3 Brogue CE
Source code: github.com/tmewett/BrogueCE, `src/brogue/IO.c`, `Items.c`, `Movement.c`, `Time.c`.
- Animations run inline. For example, a bolt pauses 16 ms per cell, only if the bolt is in view. Every pause goes through `pauseBrogue`, which splits long waits into 50 ms slices "so that we can immediately react to user interruptions" and returns true on input. Callers then set `fastForward` and draw the rest of the animation without pauses.
- The pattern is that **any input skips the rest of the current animation**.

### 3.4 DCSS
Source: `crawl-ref/docs/options_guide.txt`, github.com/crawl/crawl, master.
- `view_delay = 600` sets the speed of ranged and magic animations. `reduce_animations` shows only the final beam path. `use_animations` takes categories (beam, range, hp, monster_in_sight, pickup, monster, player, branch_entry).
- `travel_delay` (ms per travel step, or -1 to jump to the end), `explore_delay` and `rest_delay` (-1 means no display updates while resting).
- `tile_update_rate = 1000` redraws an idle screen every second. `tile_runrest_rate = 17` redraws at about 60 Hz while running or resting.

### 3.5 CDDA
CDDA uses blocking event animations (explosions, projectiles, scrolling combat text) paced by `ANIMATION_DELAY` ms per frame, which the player can disable. Idle tile animation runs on the wall clock "during the user's turn" (section 1.1).

### 3.6 Common design (synthesis)
1. The model resolves the turn instantly and emits a list of events (moved A→B, attack, hit tier, projectile path, sound).
2. The view keeps a per-entity *displayed* position and plays tweens toward the model position over a fixed short time (SPD uses 100 ms).
3. When new input or a new snapshot arrives before tweens finish, snap or accelerate them (Brogue's fast-forward). Never make input wait.
4. Animate only what is in the player's FOV, and place everything else instantly (SPD).
5. Offer settings: off, reduced or full, plus a per-frame delay (CDDA, DCSS).

For sqgame's model thread, the snapshot should carry the event list as well as the end state, so the view can stage effects without querying the model.

---

## 4. Field of view, memory, z-levels and light

### 4.1 Symmetric shadowcasting
Source: Albert Ford, "Symmetric Shadowcasting", https://www.albertford.com/shadowcasting/ (cached copy retrieved 2026-12-22; the page shows no date; the code is CC0).
- The algorithm scans four quadrants row by row, recursively or with an explicit stack. Slopes are exact rationals, `(2·col − 1)/(2·depth)`, using `Fraction`, and ties are rounded explicitly with `round_ties_up` and `round_ties_down`. **Everything is integer arithmetic**: compare fractions by cross-multiplying.
- Properties claimed:
  - Floor-to-floor symmetry, so if A sees B then B sees A.
  - Expansive walls.
  - Expanding pillar shadows.
  - No blind corners.
  - Visibility matches Bresenham lines, so targeting agrees with FOV.
- The page says it is close to Adam Milazzo's algorithm and points to RogueBasin's comparison for performance.

### 4.2 Map memory (CDDA)
Source code: `cata_tiles.cpp` and `options.cpp`.
- Every tile the player sees is memorised with its tile id, subtile and rotation (`memorize_terrain`). Out of sight, a tile drawn from memory gets `lit_level::MEMORIZED`.
- Lit levels map to atlas variants in `compute_variant_kind`: MEMORY, SHADOW for low light, NIGHT and OVEREXPOSED (night-vision goggles), and NORMAL.
- `MEMORY_MAP_MODE` presets are Darkened, Sepia (the default), Sepia Dark, Blue Dark and Custom (dark/bright RGB plus gamma). These are pre-tinted copies of the atlas, with newer shader tint paths added.
- `LIGHTING_MEMORY_BLEND` fades the edge of sight into the memory overlay.
- For sqgame: store memory per cell as compact integers (sprite id, connection mask), and draw it with one tint uniform or vertex colour rather than duplicate atlases. On a 2 GB device, CDDA's extra atlas copies would multiply texture memory.

### 4.3 Drawing z-levels below
- **CDDA (source code).** The renderer loops `cur_zlevel` from `center.z - fov_3d_z_range` up to the player's level. `fov_3d_z_range` is now a constant 10 in `game_constants.h`, and `FOV_3D_Z_RANGE` appears in options.cpp's list of removed options. Lower levels are drawn through open air, and an "open air" fog sprite or alpha (`fog_alpha`, 100 in top-down mode) darkens each level. A scan upward also draws creatures above the player.
- **Dwarf Fortress.** Source: https://dwarffortresswiki.org/index.php/Settings (no retrieval date shown). `[NUMBER_OF_LOWER_ELEVATIONS_SHOWN:8]` in d_init.txt, range 0-8.
- **Suggested approach.** Draw down to N levels, from the bottom level up. Draw each lower level with an integer darkening step per level (for example, multiply brightness by (8−d)/8). Stop a column at the first non-open cell.

### 4.4 Light as tint
In CDDA, light levels pick a variant (normal, shadow, memory), and coloured lights tint through a shader when available. **[general knowledge]** With a sprite batch, the cheapest approach is the per-vertex colour already in the batch vertex. Set it per cell from an integer light level, mapped to 0-255 through a small table, and use smooth lighting only by interpolating the four corner values.

---

## 5. Frame pacing and battery

Sources: libGDX "Continuous and Non Continuous Rendering", https://libgdx.com/wiki/graphics/continuous-and-non-continuous-rendering. Android "Optimize power efficiency", https://developer.android.com/games/optimize/power (last updated 2026-02-26). Unity, "How on-demand rendering can improve mobile performance", 2020-02-07, https://unity.com/en/blog/technology/how-on-demand-rendering-can-improve-mobile-performance. DF Settings wiki (above).

- **libGDX.** `setContinuousRendering(false)` plus `requestRendering()` stops idle redraws. In this mode a frame is drawn after an input event, `requestRendering()` or `postRunnable()`. The page says this saves "precious battery power" for games with many still frames. Scene2D actions request frames for themselves, and other animations must do the same.
- **Android.** Common targets are 30 or 60 fps. "If the display refresh rate is higher than the target frame rate ... there is no benefit ... only increased power consumption", so match the refresh rate to the target with Swappy or the frame-rate API. The page also covers the Thermal API (heat leads to downclocking) and the Game Mode API.
- **Unity.** On-demand rendering keeps input and logic at full rate while rendering at a fraction of it, and the post names turn-based games and menus as use cases.
- **Dwarf Fortress** caps graphics separately from simulation: `G_FPS_CAP` defaults to 50, and `FPS_CAP` defaults to 100.
- **DCSS** redraws an idle tiles screen every 1000 ms and about every 17 ms while running.
- **Hauberk** redraws only when its dirty flag is set.

**Typical design [synthesis].** Render on dirty. A frame is needed for a new model snapshot, input, a live tween or effect, or an animated tile visible on screen (CDDA tracks `has_animated_tiles_`). While any of these is active, render at display rate, or at a 30 fps cap set through the frame-rate API. When idle, stop rendering. If idle tile animation is wanted, run it at a low fixed rate such as 8-10 fps, or limit it to on-screen cells. On Android, **[general knowledge]** `GLSurfaceView.RENDERMODE_WHEN_DIRTY` and `requestRender()` are the platform equivalent of libGDX's switch. A Choreographer-driven loop can skip frames when nothing changed.

---

## Source list (all read 2026-12-23 unless noted)
- https://docs.cataclysmdda.org/TILESET.html
- https://raw.githubusercontent.com/CleverRaven/Cataclysm-DDA/master/doc/TILESET.md
- https://cataclysm-bn.pages.dev/mod/json/reference/graphics/tileset (Cataclysm: Bright Nights fork, same format)
- CDDA source: src/cata_tiles.cpp, src/cata_tiles.h, src/options.cpp, src/game_constants.h (github.com/CleverRaven/Cataclysm-DDA, master)
- https://doc.mapeditor.org/en/stable/reference/tmx-map-format/
- https://doc.mapeditor.org/en/stable/manual/terrain/
- https://www.boristhebrave.com/2021/11/14/classification-of-tilesets/
- https://libgdx.com/wiki/tools/texture-packer
- https://eu.esotericsoftware.com/spine-atlas-format
- https://www.aseprite.org/docs/cli/ (cached copy retrieved 2026-12-22)
- https://app.unpkg.com/aseprite-atlas@3.0.0/files/dist/types/Aseprite.d.ts
- https://developer.android.com/guide/playcore/asset-delivery/texture-compression
- https://chromium.googlesource.com/external/github.com/ARM-software/astc-encoder/+/a1abaae60e75b3a69a089a8d7d708d8d78fc3e8e/Docs/FormatOverview.md
- https://www.khronos.org/news/press/khronos-ktx-2-0-textures-enable-compact-visually-rich-gltf-3d-assets
- https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/
- Hauberk source: lib/src/engine/core/game.dart, lib/src/ui/panel/stage_panel.dart, lib/src/ui/game/game_screen.dart (github.com/munificent/hauberk)
- Shattered Pixel Dungeon source: actors/Actor.java, actors/Char.java, actors/mobs/Mob.java, sprites/CharSprite.java, scenes/GameScene.java (github.com/00-Evan/shattered-pixel-dungeon)
- Brogue CE source: src/brogue/IO.c, Items.c, Movement.c, Time.c (github.com/tmewett/BrogueCE)
- DCSS: crawl-ref/docs/options_guide.txt (github.com/crawl/crawl)
- https://www.albertford.com/shadowcasting/ (cached copy retrieved 2026-12-22)
- https://dwarffortresswiki.org/index.php/Settings
- https://libgdx.com/wiki/graphics/continuous-and-non-continuous-rendering
- https://developer.android.com/games/optimize/power
- https://unity.com/en/blog/technology/how-on-demand-rendering-can-improve-mobile-performance

Not researched: SpriteStudio's own file format (SSPJ/SSAE), which is outside this brief.

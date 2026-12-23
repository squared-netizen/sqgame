# 17. Rendering and tilesets

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 17 in the plan's Sprint 1.

Drawing the bubble on the phone: tiles, entities, fields, light and fog
from tilesets a phone can hold, with sprite animation.

## 1. Jesse's vision

Tilesets a phone can hold: pages of at most 2048 or 4096 pixels, loaded
on demand (the plan's Should). Sprite animation, with SpriteStudio as
inspiration: "I like the idea of using sprite animations in the game, but
i dont know how that would work with tweening" (Sprint 8 note).

## 2. What exists

**CDDA** (about 21,500 lines for rendering and tilesets): tile and ASCII
modes; tilesets as image sheets with JSON naming each sprite, layered by
terrain, furniture, items, monsters, overlays; the UltiCa tileset is
what sqgame's first research measured (the debug build's art, fetched
by `tools/dev_tiles.lua` and never committed).

**SpriteStudio:** parts on a timeline with keyframes for position,
rotation, scale, opacity and draw order; values between keys interpolated
(linear by default, or Bezier, Hermite, ease in and out); a "reference
cell" key swaps which image a part shows (an eye blinking). This answers
Jesse's question: frame-by-frame sprites and tweening are not rivals;
tweening moves and turns parts between keys, cell swaps change the image.

**GridWorld:** the model carries a texture region per tile kind and
entity and never draws; `view::look` reads the world.

## 3. Responsibilities

Read the model's state through the Telegraph (squared's way) and draw it:
layers in order (terrain, furniture, fields, items, creatures, overlays,
light, fog), z-levels below seen through openings, tileset pages loaded on
demand, animations (cell swaps and tweened part keys) on the screen's
clock, never the model's turns.

It must never change the model.

## 4. Data

Tileset (pages, sprite records with layers and variants), animation
(parts, keys, interpolation, cell swaps), view settings (zoom). The view
is top-down (Jesse, 2026-12-22, open question 1).

## 5. Inputs and outputs

Reads the model's published view of the bubble; writes pixels; reports
frame time for the plan's measurements.

## 6. Equivalence classes and transitions

Sprite page: unloaded, loading, resident, evicted. Animation: idle,
playing, finished. View mode: top-down.

## 7. Boundaries

3, 7, 14 supply what is drawn; 18 draws the HUD over it; 8 Sprint's
sprite editor writes tilesets.

## 8. How the editor controls it

Tilesets and animations edited in the sprite editor (Sprint 8); the game
screen in sqIDE uses the same renderer.

## 9. Tests that prove it

Every sprite id a universe names resolves in its tileset; page memory
stays within budget while walking a long route; an animation's tweened
values match its keys at key times; frame time measured on the phone.

## 10. Proposal

A layered tile renderer on squared, tileset pages loaded on demand,
SpriteStudio-style animation (parts, keys, interpolation, cell swaps)
played on the screen's clock so turns stay discrete.

## 11. Open questions

1. Settled 2026-12-22. Asked to pick top-down, isometric or both as a
   setting, Jesse answered "top down." Only top-down is in the design.

## 12. End goal and extension options

Needed as above. Extension: universes ship their own tilesets and
animations; shaders for weather and light later.

## Sources

- [CRI Middleware: basic animation with SpriteStudio](https://blog.criware.com/index.php/2021/06/15/basic-animation-with-spritestudio/).
- Earlier research in this repo (`docs/research/sqgame.md` 1.6).
- GridWorld README in this repo.

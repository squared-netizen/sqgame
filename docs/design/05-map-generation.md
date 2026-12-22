# 5. Map generation and placed maps

Status: draft, waiting for Jesse. Review entry 5 in the plan's Sprint 1.

How the tiles of a block are made from its kind: authored layouts with
variants, nested pieces and parameters, plus maps placed by hand in a
campaign.

## 1. Jesse's vision

> I like the idea of procedural map generation. With the use of seeds and
> templates. A nuclear power plant or a space port can have a few
> variants, but thwy dont have to be unique. Much like cdda. (question 5)

Only the terrain a trip or a visit needs is generated (world notes).

## 2. What exists

**CDDA** (about 13,000 lines; `doc/JSON/MAPGEN.md`): each mapgen builds a
24 by 24 area from `rows` of characters defined through palettes
(palettes include palettes; later ones override); `fill_ter`, `set`,
`place_*`; weights pick variants; nested mapgen places small chunks by
conditions on neighbours; parameters roll once per scope. In the house
mapgens, `palettes` and `rows` are in nearly all 464, `place_nested` in
155. Its own doc admits third-party map editors are out of date.

**GridWorld:** text `.map` files with a legend, one block per z-level,
anchors, triggers, edges and entities; errors carry line numbers.

**Wave function collapse and similar** (general knowledge): good for
texture-like variety, poor at large-scale structure; often used for
filler between authored pieces.

## 3. Responsibilities

Authored layouts (rows and palettes, CDDA's way, which the tile map editor
can edit), variants by weight, nested pieces with conditions, parameters
per scope, procedural fillers (fields, forests, rubble), and placing
entities and items from groups. Placed maps from campaigns override
generation for their blocks.

It must never generate outside the block it was asked for, except where a
multi-block layout reserves its neighbours.

## 4. Data

```text
Layout    id, size in blocks, rows per z-level, palettes, places,
          nested pieces, parameters, weight
Palette   symbol -> terrain, furniture, field, item group, entity group
Piece     small layout placed by condition (neighbour kind, flag)
Placed    a campaign's hand-made map for named blocks
```

## 5. Inputs and outputs

Reads block kinds (4) and layouts (1); writes tiles (3) and creates
entities (7) once, at first generation; the result is stored (28).

## 6. Equivalence classes and transitions

Block state: not generated, generating, generated (stored), placed by a
campaign. Generation runs once per block.

## 7. Boundaries

4 says what, this system says how, 3 stores the result, 7 owns placed
entities, 28 decides when (detail from counts).

## 8. How the editor controls it

Layouts and palettes are edited in the tile map editor (Sprint 6); a
preview button generates a block with a chosen variant and parameter
values.

## 9. Tests that prove it

Every layout loads and generates without error at each variant; nested
pieces respect their conditions; every symbol resolves through its
palettes; placed campaign maps override generation.

## 10. Proposal

CDDA's layout format (rows and palettes, variants, nested pieces,
parameters), cleaned up into sqgame's JSON with one inheritance rule (1),
plus procedural fillers; generate once, store the result.

## 11. Open questions

1. Block size: 64 m (system 2's proposal) means layouts of 64 by 64
   characters, larger than CDDA's 24. Should layouts be authored at a
   smaller piece size (for example 16) and assembled into blocks? My pick:
   yes, layouts in 16-tile pieces.

## 12. End goal and extension options

Needed: layouts, palettes, variants, nesting, parameters, fillers, placed
maps. Extension: universes add layouts; space stations and ship interiors
use the same format (9, 20).

## Sources

- CDDA mapgen from the earlier research (`docs/research/sqgame.md` 1.5).
- GridWorld README in this repo.

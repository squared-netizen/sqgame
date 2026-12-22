# Cartridge manifest and share pack

Version 1. Status: accepted 2026-12-22 (Jesse, "accept cartridges"), with
his two corrections in sections 1 and 2, and the parts marked ours.
Design note 1.

What a sqgame cartridge is, what its manifest says, how cartridges load
together, and how a share pack of any size is made and taken in. The
records inside are in [data-format.md](data-format.md).

## 1. The container

A sqgame cartridge is a squared cartridge (sqcart 3.0), so squared's
reader, packing, digests and signatures work on it unchanged (ours).

**Used packaged.** The game reads a cartridge straight from its packed
`.sq` file: sqcart's reader looks up each entry and checks its digest as
it reads (Jesse, 2026-12-22: "sqcart 3.0 cartridge are designed to be
used packaged. If sqcarts where meant to only be used as archives then a
simple zip would be better."). An author edits the cartridge's source
folder in the editor, and the editor packs it (ours). Users load "a .sq
cartridge" (Jesse, 2026-12-17). How saves are written is in
[save-format.md](save-format.md).

The packed file's tree:

```text
<cartridge>.sq
  SQ-INF/manifest.json
  tree/
    data/<kind>/*.json    records
    maps/                 map layouts (note 5)
    art/                  tilesets and animations (note 17)
    text/                 later: translations
```

## 2. Kinds

| Kind | What it is | Requires |
| --- | --- | --- |
| `universe` | the setting: its worlds, rules, skills, species, items | nothing |
| `campaign` | authored content and starting state on one universe | exactly one universe |
| `adventure` | a campaign meant to be short: the only difference is intended length (Jesse, 2026-12-22: "the only difference between a campaign and an adventure is intended length") | exactly one universe |
| `addon` | adds to or changes a universe or campaign, from one sprite to a dimension (Jesse, 2026-12-17) | one or more universes or campaigns |
| `share` | a closed set of records a player shares, from one character to a universe (Jesse, 2026-12-21) | the universe, and the campaign if its records come from one |
| `save` | what play produced ([save-format.md](save-format.md)) | the exact versions it was made with |

The kind names are ours. A campaign and an adventure follow every same
rule in this spec and the others; the engine treats them alike, and the
kind only tells players and the library how long the game is meant to be.

## 3. The manifest

`SQ-INF/manifest.json` has squared's common fields, and sqgame's own
under `consumers.sqgame`, as squared's other cartridges do (ours):

```json
{
  "format": "squared-cartridge",
  "format_version": 3,
  "kind": "campaign",
  "id": "campaign.first-landing",
  "version": "0.1.0",
  "tree": "tree/",
  "title": "First Landing",
  "description": "The colony's first campaign.",
  "license": "MIT",
  "consumers": {
    "sqgame": {
      "data_format": 1,
      "requires": {
        "engine": ">=0.1.0 <0.2.0",
        "cartridges": [
          { "id": "universe.colony", "version": ">=1.0.0 <2.0.0" }
        ]
      },
      "load_after": []
    }
  }
}
```

| Field | Meaning |
| --- | --- |
| `kind`, `id`, `version` | as in section 2; `id` follows squared's id rule; `version` is semantic versioning, as squared's cartridges use |
| `data_format` | the data format version the records are written in ([data-format.md](data-format.md)) |
| `requires.engine` | the sqgame engine versions it works with, as a range |
| `requires.cartridges` | each cartridge it needs, with a version range |
| `load_after` | optional ids of add-ons it must load after when both are present, without needing them |

A `save` lists exact versions (`"=1.2.0"`), never ranges.

## 4. Load order

1. The universe first.
2. Then the campaign or adventure.
3. Then add-ons, ordered so each loads after everything it requires and
   names in `load_after`; ties are broken by id, so the order is always
   the same.
4. Then the save's own content.

A missing cartridge, a version outside a range, or a cycle refuses the
whole set, with the reason (note 1). Two add-ons that change the same
record both apply, in load order, and the editor's override report names
both.

## 5. Share packs

A share pack is a cartridge of kind `share` (note 1). It can hold one
character, a bestiary, an ecosystem, a campaign or a whole universe
(Jesse, 2026-12-21).

**Export.** The player picks records. The exporter walks every reference
from them and takes each referenced record that the pack's required
universe and campaign don't already have, until nothing new turns up. The
editor shows that closure before writing the pack (note 1).

**Records keep their ids.** A record taken from a universe keeps its full
id. A record the player's game produced (a design, a bible character)
gets the pack's own namespace, so two players' packs never collide
(ours).

**Art.** A pack carries only the sprites its own records add, and refers
to the rest by id in the universe it depends on (Jesse, 2026-12-22, "Only
new art"). The closure in this section covers records only; art follows
that rule instead (our reading of how the two fit). Every sprite a pack
adds names a fallback picture from its universe, as CDDA's `looks_like`
does, so a player who can't show it still sees a tile.

**Import.** A closed pack is added to the player's library as a
cartridge. An open pack (one that refers to something neither in it nor
in what it requires) is refused, with the list of what is missing (note
1). A pack whose universe version is outside its range is refused the
same way.

**Character card as an image.** A one-character pack can also travel
inside a PNG, Spore's way (note 31): the packed `.sq` file goes in a
private PNG chunk named `sqCa`, so the picture still opens in any viewer
and sqgame reads the pack back out (the chunk name is ours).

## 6. Tests

- A campaign that needs a newer universe is refused with a clear message
  (note 1).
- The load order is the same for every order the add-ons were installed
  in.
- Export a bestiary, import it into a clean universe of the same version:
  everything it needs comes along or is named as missing (note 1).
- A pack with a new sprite shows it; the same pack with the sprite
  removed shows the fallback picture.
- A character card written into a PNG reads back as the same pack, and
  the PNG opens in an ordinary image viewer.

## 7. Versions

This is manifest version 1, inside squared's cartridge format 3. A later
manifest version adds fields only. A reader that meets a field it doesn't
know refuses the cartridge and names the field, so nothing is silently
lost.

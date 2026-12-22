# 1. Ids, data loading, inheritance, cartridges and sharing

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 1 in the plan's Sprint 1.

How every record a game needs (species, items, recipes, maps, Cast,
dramas, designs) is named, written, inherited, loaded from cartridges,
merged with add-ons, and shared between players in any size from one
character to a whole universe.

## 1. Jesse's vision

> We should use a data driven fromate of our own, taking lessons about the
> good and bad of CDDA. Could be lua or json, or some combination?
> (question 1, 2026-12-17)

> The Universe has 1 or more dimensions. [...] A small Adventure should
> function similarly to a full campaign. A ln Adventure or Campaign
> contains authored content and maybe specially choosen seeds. [...] A
> plugin or DLC adds to published Universes or Campaigns, they can be as
> small as changing a since sprite to as heavy as adding another dimension
> to a universe. (question 6)

> As for players sharing content thats part of the systems design. players
> can share as little as a single character entery from their character
> bible to an entire ecosystem and beastiary, to an entire universe.
> (2026-12-21)

## 2. What exists

**CDDA** (`json`, `generic_factory`, `init`, `mod_manager`; about 9,800
lines): objects loaded by `"type"` with string ids and interned int ids;
`copy-from`, `extend` and `delete` for inheritance, which its own docs say
"is not always completely standard between types". A mod is a folder with
`modinfo.json`, a load order and dependencies; 48 mods ship in the repo.
CDDA removed Lua because about 24,000 lines of bindings served about
2,000 lines of Lua and every internal change risked breaking them.

**Foundry VTT:** compendium packs each hold one kind of document (actors,
items, journal entries, scenes, tables, playlists, macros); an Adventure
document bundles several kinds for import as a whole. Modules carry packs
to other worlds. This is the closest existing model of "share one entry or
a whole adventure".

**Spore:** every creation is a small PNG card with its data inside,
shareable anywhere an image goes.

**Neverwinter Nights and tabletop games** (earlier research): a module
names the hak paks it needs; settings, rules and adventures as layers.

**What modders say about CDDA's JSON** (earlier research and general
knowledge): `copy-from` is loved; inconsistent inheritance between types
and silent typos are hated; load-order conflicts between mods are the
classic pain.

## 3. Responsibilities

- **Ids:** every record has a string id unique within its kind and an
  interned integer id for speed; ids are namespaced by the cartridge that
  made them.
- **Kinds:** a fixed list of record kinds the engine knows (species, body
  plan, material, process, part, component, frame, recipe, frame family,
  skill, proficiency, plot template, map, palette, Cast entry, ...).
- **Inheritance:** one rule for every kind: `copy-from` an id, then fields
  set, extended or removed, the same for all kinds.
- **Cartridges:** universe, campaign (and adventure, a small campaign),
  add-on, and the save. Each names what it needs with versions.
- **Merging:** load order by dependency; a later cartridge may add,
  override or remove records of an earlier one, and every override is
  recorded so the editor can show who changed what.
- **Sharing in every size:** a **share pack** holds any closed set of
  records: one character card, a bestiary, an ecosystem, a campaign or a
  universe. Its loader pulls in only what the records refer to and checks
  that everything they need is present or declared as a dependency.
  The dependency closure covers records only. Art follows "Only new art"
  (open question 2): a pack carries the sprites its own records add, and
  the rest are referred to by id in the universe it depends on (our
  reading of how the two fit, 2026-12-22).
- **Validation:** every field checked on load, unknown fields and broken
  references are errors with file and line.

Data supplies parameters to the core systems' resolution functions and
never replaces them (Jesse, 2026-12-22): no record kind holds logic that
stands in for an engine resolution function.

It must never: let two records share an id within a kind; load a record
that refers to something missing; or change engine vocabulary (29).

## 4. Data

Decided (Jesse, 2026-12-22, "JSON only"): **every record is JSON; Lua
stays out of records**, and a few small engine hooks remain a later,
separate decision. JSON is what the editor's forms read and write, what
CDDA modders know, and what squared's tools already parse; Lua for data
would make records programs, which the editor cannot edit as forms.

```text
cartridge/
  SQ-INF/manifest.json   kind (universe | campaign | adventure | addon |
                         share), id, version, needs: [ {id, version} ]
  data/<kind>/*.json     records: { "kind", "id", "copy-from"?, ...fields }
  maps/, art/, text/     assets referred to by records
```

**Integers** (Jesse, 2026-12-22): every number in a record is an integer
in the unit its schema names (grams, millimetres, millilitres, turns,
per-mille for fractions). The loader rejects a decimal point in a field
that is not declared otherwise, with file and line. A field may be
declared as a fraction only where no reasonable integer unit exists, and
the schema then says why.

A share pack is a cartridge of kind `share`; a single character card is a
share pack whose one record is a bible entry, also carried inside a PNG
card for sharing as an image (31).

Art in a share pack (Jesse, 2026-12-22, "Only new art", open question 2):
a pack carries only the sprites its own records add. Sprites from the
universe it depends on are referred to by id. A receiver who lacks a
sprite sees a fallback picture, named in the record as CDDA's
`looks_like` does, so no tile is ever blank.

RAM: records are loaded into typed arrays by kind and indexed by int id;
strings are interned. Only the universe and campaign in play are loaded.

## 5. Inputs and outputs

- Reads: cartridges from the player's library and the save.
- Gives: `find<Kind>(id)`, typed iteration by kind, where a record came
  from (cartridge, file, line, overrides), and `export(records) -> share
  pack` with its dependency closure.
- Writes: nothing at play time except the save's own content table
  (designs, bible entries, generated records).

## 6. Equivalence classes and transitions

- **Record state:** declared, inherited (copy-from resolved), validated,
  loaded, overridden (by a later cartridge).
- **Cartridge state:** found, needs met, loaded, refused (with the reason:
  a missing or wrong-version dependency, a validation error).
- **Share pack completeness:** closed (everything it refers to inside or
  declared), open (refers to something absent; refused on import with the
  list of what is missing).

## 7. Boundaries

- Every other system reads records through this one and never parses
  files itself.
- **15 Saving:** the save is a cartridge-like store of what play produced;
  it names the universe and campaign versions it was made with.
- **31 Cast:** bible entries are records of a kind; the character bible is
  a library of share packs.
- **30 Design:** designs are records written into the save.
- squared's extension plan: universe and campaign are cartridge kinds that
  squared should know about (the plan's task list).

## 8. How the editor controls it

Every kind has a form generated from its schema, with inheritance shown
(inherited fields greyed, overridden ones marked) and the override chain
across cartridges. Export picks records and shows the dependency closure
before writing a share pack.

## 9. Tests that prove it

- Every kind's schema round-trips: load, save, load gives equal records.
- `copy-from` gives the same result for every kind (one shared test run
  over each kind).
- Unknown fields, missing references and duplicate ids fail with file and
  line.
- Load order: an add-on overriding a universe record wins, and the editor
  report names both.
- Export a bestiary, import it into a clean universe of the same version:
  every creature, body plan and material it needs comes along or is named
  as missing.
- A campaign asking for a newer universe version is refused with a clear
  message.

## 10. Proposal

1. JSON records, one inheritance rule for all kinds, strict validation.
2. Cartridge kinds: universe, campaign, adventure, add-on, share, and the
   save.
3. Share packs as closed sets of records, from one character card to a
   universe, with dependency closure on export (records only; art as in
   open question 2) and checks on import.
4. Lua stays out of data; the plan's small Lua hooks are a later, separate
   decision.

## 11. Open questions

1. Settled 2026-12-22, his words "JSON only": records are JSON only; logic
   stays in the engine's resolution functions.
2. Settled 2026-12-22. Asked whether a share pack carries its art
   (always, only new art, or the sharer's choice), Jesse picked "Only new
   art" (the option's label): new sprites go in, the rest are referred to
   by id, and a missing sprite falls back to another picture.

## 12. End goal and extension options

Needed: ids, kinds, inheritance, validation, cartridge kinds and loading,
merging with override reports, share packs.

Extension options: new record kinds as systems grow; a sharing hub
outside the game later; migrations that let a universe's new version open
old saves.

## Sources

- Earlier research in this repo: `docs/research/sqgame.md` section 1.9,
  `docs/research/editor-player.md` section 6.
- [Foundry VTT: compendium packs](https://foundryvtt.com/article/compendium/).
- [Game Developer: Spore's cross-pollination at GDC](https://www.gamedeveloper.com/game-platforms/gdc-i-spore-i-producer-shaw-details-cross-pollination).

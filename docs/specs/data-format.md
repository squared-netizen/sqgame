# Data format

Version 1. Status: accepted 2026-12-22 (Jesse, "Accept data format"),
including the parts marked ours. Design note 1.

How every record a game needs is written as JSON: files, ids, kinds,
inheritance, merging across cartridges, integer units, rounding and
validation. The cartridge that holds the files is in
[cartridges.md](cartridges.md).

## 1. Files

- Records are JSON (RFC 8259), UTF-8, under a cartridge's `data/` folder
  (Jesse, 2026-12-22, "JSON only").
- A file holds one record object or an array of record objects. Files are
  grouped in folders by kind (`data/terrain/*.json`); the folder is a
  convention, the `kind` field decides (ours).
- A field named `//` is a comment and is ignored (CDDA's habit; ours).
- Files load in path order inside a cartridge (byte order of the path,
  ours), so a load is the same every time.

## 2. Records

```json
{
  "kind": "terrain",
  "id": "wall.concrete",
  "copy-from": "wall.base",
  "name": "concrete wall",
  "move_cost": 0,
  "materials": [ { "material": "concrete", "portion": 1000 } ]
}
```

| Field | Required | Meaning |
| --- | --- | --- |
| `kind` | yes | one of the engine's record kinds (section 3) |
| `id` | yes | the record's id within its kind (section 4) |
| `copy-from` | no | the id of a record of the same kind to start from |
| `abstract` | no | `true`: a template used only by `copy-from`, never loaded as a record |
| `extend`, `delete`, `relative` | no | inheritance operations (section 5) |
| `overwrite`, `disable` | no | merging across cartridges (section 6) |
| any other | per kind | the fields of that kind's schema |

## 3. Kinds

The engine has a fixed list of kinds (design note 1). Data cannot add a
kind. Each kind's schema is engine code: field names, types, units,
defaults and which are required. The engine exports every schema as JSON
Schema (draft 2020-12) for the editor's forms and for checking files
outside the game (ours).

Sprint 2 needs these kinds: `universe` (the universe's own settings),
`world` (a grid's settings, [map-model.md](map-model.md)), `terrain`,
`furniture`, `field`, `trigger`, `material`. Later sprints add the rest
of note 1's list.

## 4. Ids

- **Form:** squared's id rule (`sq.declare`): 1 to 64 characters of
  `a-z`, `0-9`, `.`, `-` and `_`, starting with a letter or a digit
  (ours, so the editor and squared check ids the same way).
- **Unique within a kind** in one cartridge. Two kinds may share an id.
- **Namespaced by cartridge:** a record's full id is `<cartridge id>:<id>`
  (`universe.colony:wall.concrete`). The `:` cannot appear in an id, so
  the split is never ambiguous (ours).
- **References** may leave out the namespace. A bare id is looked up in
  the record's own cartridge, then in each cartridge it requires, in load
  order. If two required cartridges both have it, the reference is an
  error and must be written in full (ours).
- **Integer ids:** at load, every record gets an integer id per kind,
  given in load order, for speed. Integer ids are never written to a
  save or a share pack, because they change when cartridges change; files
  store string ids (see the palettes in [save-format.md](save-format.md)).
  Terrain and furniture integer ids are 16-bit, because a map cell holds
  them (note 3), so a game can have at most 65,535 of each.

## 5. Inheritance (one rule for every kind)

Design note 1: `copy-from`, then fields set, extended or removed, the same
for all kinds. In order:

1. **copy-from:** start from a copy of the named record (resolved first,
   so chains work). A cycle is an error.
2. **set:** each schema field written in the record replaces the copied
   value.
3. **relative:** `"relative": { "move_cost": 2 }` adds an integer to a
   copied integer field.
4. **extend:** `"extend": { "flags": ["flammable"] }` appends to a list
   field, or adds keys to an object field.
5. **delete:** `"delete": { "flags": ["opaque"] }` removes values from a
   list field; `"delete": ["description"]` returns fields to their
   defaults.

CDDA's `proportional` is left out, because multiplying by a fraction breaks
the integer rule (ours). A schema that needs a scaled value takes it in
per-mille and says so.

## 6. Merging across cartridges

Load order is set by [cartridges.md](cartridges.md). When a later
cartridge has a record of the same kind and full id as an earlier one,
sqgame follows squared's merge rule (`sq.declare`, ours):

- **Patch:** by default the later record changes only the fields it
  names, with the inheritance operations of section 5 applied to the
  earlier record.
- **Overwrite:** `"overwrite": true` replaces the earlier record whole.
- **Disable:** `"disable": true` removes it. A reference to a disabled
  record is an error, so an add-on that disables something must also
  change what referred to it.

To change another cartridge's record, a later cartridge writes its full
id (`"id": "universe.colony:wall.concrete"`). Every patch, overwrite and
disable is kept in the record's history, so the editor can show who
changed what.

## 7. Integers and units

Every number in a record is an integer (Jesse, 2026-12-21 and
2026-12-22). A number with `.`, `e` or `E` is an error unless the schema
declares that field a fraction and says why. Each integer field has a
width (8, 16, 32 or 64 bits, signed or not) and a unit, and a value out
of range is an error.

| Quantity | Unit | Note |
| --- | --- | --- |
| Mass | gram | |
| Length | millimetre | |
| Map distance | tile (1 m) | note 2 |
| Volume | millilitre | a storey cell is 3,000,000 ml ([map-model.md](map-model.md)) |
| Time | turn (1 second) | note 6 |
| Fraction | per-mille (1000 = whole) | |
| Temperature | hundredth of a degree Celsius | ours |
| Heading | 0 to 7, 45° each, 0 north, clockwise | note 9 |
| Money | the universe's smallest coin | per universe |

Other kinds add units as they need them; this table grows with them.

## 8. Rounding

Every integer division in the engine and in data rules rounds toward
minus infinity (floor), and a remainder is never negative (ours). So
`-1 / 16` is `-1`, which is what coordinates need ([coordinates.md](coordinates.md)),
and every system rounds the same way. A per-mille share of `x` is
`floor(x * p / 1000)`. Intermediate products use 64 bits.

## 9. Text

Text shown to players is a plain string in the record (`"name"`). Ids are
never shown to players. Translation is an extension: a later version adds
a `text/` folder of translations keyed by kind and id.

## 10. Validation

Every field is checked on load (note 1). These are errors, reported as
`file:line:column: kind id: field: message`, and a cartridge with errors
is refused:

- an unknown field, a missing required field, or a wrong type;
- a decimal number where the schema wants an integer, or a value out of
  range;
- a bad id, a duplicate id in one cartridge, or a reference that resolves
  to nothing, or to more than one record;
- a `copy-from` cycle, or a disable of something that isn't there.

## 11. Tests

- Every kind's schema round-trips: load, write, load gives equal records.
- One test run over every kind proves inheritance gives the same result
  for each (note 1).
- Each error in section 10 fails with the right file and line.
- An add-on's patch, overwrite and disable each give the expected record,
  and the history names every cartridge involved.
- `floor` division matches the table cases for negative numbers.

## 12. Versions

This is data format 1. A cartridge states the data format it was written
for ([cartridges.md](cartridges.md)). A later format that changes a field's
meaning gives the engine a migration for older cartridges, and a format
the engine doesn't know is refused with a message.

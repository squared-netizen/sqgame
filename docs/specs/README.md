# sqgame specifications

A specification is a written contract that other systems, the editor or
players' cartridges depend on, so it is exact and versioned (Jesse,
2026-12-21: "a lot needs designed and a few specifications will be
needed"). The full list is in [../design/README.md](../design/README.md).
Each spec is accepted by Jesse before code that depends on it is written
(2026-12-22, "Sprint 2 specs first").

Every spec marks what came from Jesse's answers and what is our proposal.
"Ours" means a choice we made that he accepts with the spec as a whole, or
corrects.

## Sprint 2

| Spec | File | Version | Status |
| --- | --- | --- | --- |
| Data format | [data-format.md](data-format.md) | 1 | accepted 2026-12-22 ("Accept data format") |
| Cartridge manifest and share pack | [cartridges.md](cartridges.md) | 1 | accepted 2026-12-22, with his corrections |
| Coordinate ladder | [coordinates.md](coordinates.md) | 1 | accepted 2026-12-23 ("accept coordinates") |
| Multi-scale map model | [map-model.md](map-model.md) | 1 | accepted 2026-12-23, with his additions and local space |
| Save format | [save-format.md](save-format.md) | 1 | accepted 2026-12-23, with his note on threads |
| Stored chunk and difference format | [stored-chunks.md](stored-chunks.md) | 1 | accepted 2026-12-23 ("Accept chunk format") |

All six Sprint 2 specs are accepted (2026-12-23), so Sprint 2's code can
start.

## Rules for every spec

- **Versioned.** Each spec has an integer version. A change that an older
  reader cannot read raises it, and the spec says how to migrate.
- **Integers.** Every number is an integer in a named unit (Jesse,
  2026-12-21), unless the spec says why not.
- **squared first.** Where squared already has a format or rule (the
  cartridge container, ids, merging), sqgame uses it and says so.

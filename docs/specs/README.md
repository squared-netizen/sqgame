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

## Sprint 3

Drafted 2026-12-23 for Jesse to accept one at a time, before Sprint 3's
code (as he chose for Sprint 2, "Sprint 2 specs first").

| Spec | File | Version | Status |
| --- | --- | --- | --- |
| Entity model, with footprints | [entity-model.md](entity-model.md) | 1 | accepted 2026-12-23 ("Accept entity model") |
| Attributes, derived values and pools | [attributes.md](attributes.md) | 1 | accepted 2026-12-23 ("Accept attributes"), with his scale and formulas |
| Skills, proficiencies and outcomes | [skills.md](skills.md) | 1 | accepted 2026-12-23 ("Seems fine"), rust after a month |
| Resolution functions: checks, attacks and reactions | [resolution.md](resolution.md) | 1 | accepted 2026-12-23 ("Accept resolution"), no dice |
| Damage types and armour | [damage.md](damage.md) | 1 | accepted 2026-12-23 ("accept and fix") |
| Items, pockets and wear | [items.md](items.md) | 1 | accepted 2026-12-23 |
| Verb table and acts | [verbs.md](verbs.md) | 1 | accepted 2026-12-23 |
| Minds and hand-written behaviour | [behaviour.md](behaviour.md) | 1 | accepted 2026-12-23 |
| Vehicles, vessels and crossing grids | [vehicles.md](vehicles.md) | 1 | accepted 2026-12-23 |

## Sprint 4

Drafted 2026-12-23 for Jesse to accept one at a time, before Sprint 4's
code. Research: [../research/sprint4-console-touch.md](../research/sprint4-console-touch.md)
and [../research/sprint4-tiles-rendering.md](../research/sprint4-tiles-rendering.md).

| Spec | File | Version | Status |
| --- | --- | --- | --- |
| The player program, screens and the game loop | [player-app.md](player-app.md) | 1 | accepted 2026-12-23, the test compound outside the frontier fort |
| The bubble view: sight, memory and the snapshot | [bubble-view.md](bubble-view.md) | 1 | accepted 2026-12-23 |
| Tileset and animation format | [tileset.md](tileset.md) | 1 | accepted 2026-12-23, CDDA tiles in development builds only |
| HUD layout, gestures and bindings | [hud.md](hud.md) | 1 | accepted 2026-12-23: 43 bindings, one button type, tap to inspect, the look pane |
| Command registry and the debug console | [commands.md](commands.md) | 1 | accepted 2026-12-23: the console in debug builds only |

All five Sprint 4 specs are accepted (2026-12-23); Sprint 4's code waits
on Jesse's go-ahead.

## Rules for every spec

- **Versioned.** Each spec has an integer version. A change that an older
  reader cannot read raises it, and the spec says how to migrate.
- **Integers.** Every number is an integer in a named unit (Jesse,
  2026-12-21), unless the spec says why not.
- **squared first.** Where squared already has a format or rule (the
  cartridge container, ids, merging), sqgame uses it and says so.

## Sprint 5

Drafted 2026-12-24 for Jesse to accept one at a time, after he picked
Sprint 5 to come next and the play window in sqIDE ("Play window in
sqIDE"). Research: [../research/sprint5-test-play.md](../research/sprint5-test-play.md).

| Spec | File | Version | Status |
| --- | --- | --- | --- |
| Test play: Run, Run here and the play window | [test-play.md](test-play.md) | 1 | accepted 2026-12-24 ("Accept") |
| The editor link: sqIDE to the running game | [editor-link.md](editor-link.md) | 1 | accepted 2026-12-24 ("Accept") |
| The sqgame plugin for sqIDE | [sqgame-plugin.md](sqgame-plugin.md) | 1 | accepted 2026-12-24 ("Accept") |

All three Sprint 5 specs are accepted (2026-12-24); Sprint 5's code waits
on Jesse's go-ahead.

## Inventory, equipment and the character sheet (after Sprint 5)

Drafted 2026-12-24 after Jesse's answers to the plan's questions
([../plans/inventory-and-sheets.md](../plans/inventory-and-sheets.md)),
for him to accept one at a time. He said items will be tuned in the
sprint ("the way items work will need to be tuned as we get to the
appropriate sprint"), so their numbers are placeholders.

| Spec | File | Version | Status |
| --- | --- | --- | --- |
| Items, pockets, hands and wear | [items.md](items.md) | 2 | accepted 2026-12-24 ("Accept") |
| The inventory and the character sheets | [sheets.md](sheets.md) | 1 | accepted 2026-12-24 ("Accept") |

Both specs for the inventory sprint are accepted (2026-12-24); its code
waits for the sprint (after Sprint 5) and Jesse's go-ahead.

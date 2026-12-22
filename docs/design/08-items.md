# 8. Items: materials, contents, containers and uses

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 8 in the plan's Sprint 1.

Objects small enough to carry: what they are made of, what they hold, how
they are worn, wielded and used, and how they wear out.

## 1. Jesse's vision

Objects follow the crafting form: a frame and components, components from
parts, parts from materials (2026-12-20). Every entity at fine detail:
materials, contents, parts that wear and break (hard constraint). Standard
verbs like CDDA's: reload, unload, wear, wield (Sprint 11 note).

## 2. What exists

**CDDA** (about 64,900 lines; `doc/JSON/ITEM.md`, read 2026-12-22): item
types (generic, tool, gun, magazine, armour, comestible, book, and more)
as JSON; the **pocket** system: each item has pockets with a type
(container, magazine, magazine well, and others), a maximum volume and
weight, a maximum item length, rigid or not (a jar is rigid, a bag grows
with its contents), watertight, airtight, ammo restrictions, and sealed
data (sealed pockets slow spoilage). Players welcomed pockets for ending
"infinite bag" nonsense and complained about the menus they added
(general knowledge). Items store their crafted components.

**GridWorld:** an entity stands on a tile or is carried, never both;
inventories are intrusive lists; no cycles; dropping a carrier drops its
contents.

## 3. Responsibilities

Item kinds as frames (11) with uses; pockets with CDDA's limits; wear and
wield slots on bodies (7); charges, ammo and magazines; spoilage and decay
over time; wear and damage per component; stacks (identical items share
one record and a count).

It must never let an item be in two places, or let a pocket hold more
than its limits.

## 4. Data

```text
ItemKind  frame (11), uses (verbs it supports), pockets, wear data
          (layers, coverage, encumbrance), wield data
Pocket    type, max volume, max weight, max length, rigid, watertight,
          airtight, restrictions, sealed
Item      entity (7) + Frame + Contents + Wear + count (stacks)
Resist    SDC, DR per physical damage type, ER per energy type,
          sensitive flag (Jesse's pointwells, 2026-12-22)
```

Every item is an object with SDC, DR and ER from its materials and
thickness (10). Worn armour gives its wearer its SDC pool and DR and ER;
a sensitive item (a computer, a scope) breaks on any pass-through or any
damage past its DR.

## 5. Inputs and outputs

Gives: put, take, wear, take off, wield, reload, unload, use, and the
checks for each (29 verbs); total volume and weight for carry limits.
Writes: contents and wear components.

## 6. Equivalence classes and transitions

Item place: on a tile, in a pocket, worn, wielded. Condition: new, worn,
marked, damaged, broken (per component; broken when SDC is gone, or at
once for a sensitive item hit past its DR). Pocket: empty, partly full, full,
sealed.

## 7. Boundaries

11 makes and takes apart; 7 stores; 10 uses weapons and armour; 21 and 16
use verbs; 28 counts stocks outside the bubble.

## 8. How the editor controls it

Item kinds are forms; the debug console spawns items into any pocket.

## 9. Tests that prove it

Pocket limits on table cases (a long rod refuses a short bag); no cycles
(a bag cannot go inside itself); stacks split and merge without losing
count; wear on a component lowers only its share; spoilage slows in a
sealed pocket.

## 10. Proposal

CDDA's pockets and verbs on top of the crafting chain's frames and
components, GridWorld's single-place rule, stacks as counts.

## 11. Open questions

None for Jesse yet.

## 12. End goal and extension options

Needed as above. Extension: universes add item kinds and pocket types;
designs (30) add item kinds in play.

## Sources

- CDDA `doc/JSON/ITEM.md` (pockets section), read 2026-12-22.
- GridWorld README in this repo.

# Items, pockets and wear

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept items"), including
the parts marked "ours". Sprint 3. Design notes 8, 11, 10; Jesse's "Roles"
(2026-12-22).

The item record and its roles, stacks, pockets, wearing and wielding:
what Sprint 3 needs for weapons, armour, ammunition, containers and the
parts vehicles are built from. Recipes, processes and spoilage come with
crafting (system 11), later.

## 1. One item record with roles

Jesse (2026-12-22, "Roles"): an item is one record, CDDA style, and part,
component and frame are roles an item plays where it's used, not record
kinds. Kind `item`:

```json
{
  "kind": "item",
  "id": "knife.combat",
  "name": "combat knife",
  "materials": [ { "material": "steel", "portion": 800 },
                 { "material": "polymer", "portion": 200 } ],
  "mass_g": 300, "volume_ml": 250, "length_mm": 300,
  "thickness_mm": 5,
  "melee": { "specialization": "blades", "accuracy": 1,
             "ap_cost": 80, "reach": 1,
             "damage": [ { "type": "stab", "amount": 4, "pv": 1 } ] },
  "wield": { "hands": 1 }
}
```

| Field | Meaning |
| --- | --- |
| `materials` | material and portion in per-mille; portions add to 1000 (note 11: every item knows its materials) |
| `mass_g`, `volume_ml`, `length_mm` | integer, in the data format's units |
| `thickness_mm` | sets SDC from the main material ([damage.md](damage.md), section 3) |
| `flags` | from the engine's item flag list |
| `stack_max` | how many make one stack; 1 for items that can't stack |
| roles | each optional: `melee`, `ranged`, `ammo`, `armour`, `pockets`, `wield`, `vehicle_part` |

Damage is a fixed integer `amount`, not dice (Jesse, 2026-12-23: "No
dice"); the hit's tier scales it ([resolution.md](resolution.md),
section 4).

## 2. Roles for Sprint 3

| Role | Fields |
| --- | --- |
| `melee` | `specialization`, `accuracy`, `ap_cost`, `reach` (tiles), `damage` (instances, [damage.md](damage.md), section 2); Strength's modifier adds to bash and cut damage (ours) |
| `ranged` | `specialization`, `ammo_type`, `accuracy`, `range_increment` (tiles), `range_max`, `recoil`, `aim_max`, `ap_cost`, `burst` (shots, 0 for none) |
| `ammo` | `ammo_type`, `damage` (instances; ballistic is `lethal` by rule) |
| `armour` | `layer`, `covers` (body part ids), `coverage` (per-mille of each part), `encumbrance`; resistance from materials or set |
| `pockets` | a list of pockets (section 4) |
| `wield` | `hands` (1 or 2) |
| `vehicle_part` | the part's vehicle role and stats ([vehicles.md](vehicles.md), section 2) |

A gun's damage comes from its ammunition, as in CDDA; the gun adds its
`accuracy` and `recoil` (ours). Weapon stats from the design skill's
relations (note 30) replace hand-set numbers when designs come.

## 3. An item in the world

An item is an object entity ([entity-model.md](entity-model.md)) with an
`Item` component:

| Field | Width | Meaning |
| --- | --- | --- |
| kind | 32 bits | the record's integer id |
| count | 32 bits | items in this stack |
| charges | 32 bits | rounds, fuel or uses left, if the item has any |
| grade | 8 bits | rough, fair, fine, precision (note 11), 0 if it has none |

**Stacks** (note 8): items of the same kind, grade and condition, with
empty pockets and full SDC, share one entity and a count (ours for what
makes two items the same). Splitting and merging keep the count exact; a
damaged item leaves its stack.

## 4. Pockets

CDDA's pocket system (note 8):

| Field | Meaning |
| --- | --- |
| `type` | `container`, `magazine`, `magazine_well`, `holster`, `armour_plate` (ours, from CDDA's list) |
| `max_volume_ml`, `max_weight_g`, `max_length_mm` | the limits |
| `rigid` | a rigid pocket (a jar) keeps its volume; a soft one (a bag) adds its contents' volume to the item's (CDDA) |
| `watertight`, `airtight` | for liquids and gases |
| `ammo_types` | for magazines and wells |
| `capacity` | rounds, for magazines |
| `item_kinds` | for wells and holsters: which items fit |

Rules: an item goes into a pocket only if it fits all its limits; an
item can't go inside itself or anything inside it (no cycles, GridWorld);
dropping a container drops its contents with it (GridWorld).

## 5. Wearing

- **Layers** (CDDA's, ours): skin-tight, normal, outer, strapped. A
  part's armour is hit outermost first ([damage.md](damage.md), section
  5).
- **Coverage:** whether a hit on a covered part meets the armour is
  chosen by its `coverage` share, as the hit's body part is (chance as an
  aggregator, [resolution.md](resolution.md), section 1; ours).
- **Covers** names part ids; a wearer whose body plan lacks one of them
  can't wear it (ours: armour made for a biped doesn't fit a dog).
- **Encumbrance** adds up per part (ours): each 10 on the arms is -1 to
  melee and ranged totals; each 10 on the legs is -1 to dodge and adds 10
  per-mille to step costs.

## 6. Wielding

Hands come from the wielder's parts with the `manipulate` function
([entity-model.md](entity-model.md), section 4): a severed or broken arm
loses its hand. A two-handed item needs two free hands. Unarmed attacks
use the body's own `natural_attacks` from its species (a fist, a bite),
written like a `melee` role (ours).

## 7. Carrying

Total weight against carry weight ([attributes.md](attributes.md),
section 3): over it, each tenth over costs 10 action points per turn
(ours); over twice the limit the carrier can't move.

## 8. Tests

- Pocket limits on table cases: a 400 mm rod refuses a bag whose
  `max_length_mm` is 300; a 3 l bag refuses 4 l of things.
- No cycles: a bag can't go into itself or into a pouch inside it.
- Stacks split and merge without losing count; damaging one item from a
  stack of ten leaves nine in the stack and one apart.
- A soft bag's volume grows with its contents; a rigid jar's doesn't.
- Reloading a magazine moves rounds from an ammo stack, and the gun fires
  that ammunition's damage.
- Armour made for a biped refuses a quadruped; a two-handed weapon
  refuses a wielder with one working arm.
- Every loaded item resolves to materials whose portions add to 1000.

## 9. Versions

This is items 1. Adding a role or a pocket type raises the version; a
change to the `Item` component's fields gives its save migration.

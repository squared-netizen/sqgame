# Items, pockets and wear

Version 2. Status: accepted 2026-12-24 (Jesse, "Accept"), including the
parts marked "ours", for the inventory, equipment and character sheet
sprint (after Sprint 5).
Version 1 was accepted 2026-12-23 (Jesse, "Accept items"); sections 1 to
3 are version 1's with new fields, sections 4 onwards are new or
rewritten. Design notes 8, 11, 10; Jesse's "Roles" (2026-12-22); the plan
[../plans/inventory-and-sheets.md](../plans/inventory-and-sheets.md) and
its research
[../research/inventory-and-equipment.md](../research/inventory-and-equipment.md).

Jesse (2026-12-24): "the way items work will need to be tuned as we get
to the appropriate sprint." Every number here is a placeholder, and the
rules are a starting design to build, play and tune.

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
| `wield` | `hands` (1 or 2), `light` (true for a light weapon), `off_hand` and `one_hand` blocks (section 6) |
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

CDDA's pocket system (note 8), numbered and with rules:

| Field | Meaning |
| --- | --- |
| `type` | `container`, `magazine`, `magazine_well`, `holster`, `armour_plate` (ours, from CDDA's list) |
| `name` | what the player sees ("left trouser pocket", "main compartment"); default from the type (ours) |
| `max_volume_ml`, `max_weight_g`, `max_length_mm` | the limits |
| `rigid` | a rigid pocket (a jar) keeps its volume; a soft one (a bag) adds its contents' volume to the item's (CDDA) |
| `watertight`, `airtight` | for liquids and gases |
| `ammo_types` | for magazines and wells |
| `capacity` | rounds, for magazines |
| `item_kinds`, `item_flags` | for wells and holsters: which items fit (a holster for pistols, a sheath for knives) |
| `reach_ap` | new: action points to take an item out at best (CDDA's `moves`); default by type (ours: holster 20, container 50, a pack's main compartment 100) |
| `volume_encumbrance` | new: per-mille of the contents' volume that adds to the wearer's encumbrance on the covered parts (CDDA's `volume_encumber_modifier`; ours: 1000 for soft pockets, 0 for rigid) |

**Pockets by number** (new): an item's pockets are numbered in the order
the record lists them, from 0. An item in a container is at
`Location{carried, holder: the container, slot: pocket number}`
([entity-model.md](entity-model.md)); the engine has always had the slot
byte and wrote 0.

**Pocket rules** (new, CDDA's pocket settings, saved per item in the
world, not per record):

| Rule | Meaning |
| --- | --- |
| `priority` | integer; higher fills first when the engine picks (default 0) |
| `allow` | item kinds or categories only these go in on their own |
| `block` | item kinds or categories that never go in on their own |
| `manual` | true: the engine never fills it on its own; only Move to does |

Rules only steer the engine's choice; Move to (the player's own act)
ignores them, within the pocket's limits. A holster's `item_kinds` are a
limit, not a rule: an empty holster never takes a can (a CDDA complaint).

Limits, as version 1: an item goes into a pocket only if it fits all its
limits; an item can't go inside itself or anything inside it (no cycles,
GridWorld); dropping a container drops its contents with it (GridWorld).

**Best fit** (Jesse, 2026-12-24, "Best fit"): when an act puts an item
away without naming a pocket (pick up, put away, a loadout), the engine
lists every pocket the item fits, held and worn, and takes the one with
the highest `priority`, then the lowest reach cost (section 5), then the
least room left after it goes in, then the lowest pocket number (a fixed
order, so the same state always gives the same pocket). Rules `allow`,
`block` and `manual` remove pockets from the list first. With no pocket
left, the item goes into a free hand; with no free hand, the act is
refused ("nowhere to put it"). The message names the pocket ("You put the
knife in your sheath").

## 5. Reach time

Taking an item out of a pocket or putting it in costs (ours, all
placeholders):

```text
reach = pocket.reach_ap
      + 25 × containers outside it that are carried, not worn
        (a pouch inside a backpack inside a duffel: 2 × 25)
      + the hands' encumbrance (each 10 on the arms: +10)
      + the item's handling cost from Sprint 4 (size, weight, flags)
```

A worn item's pockets count from the item, so a belt holster is quick and
a backpack's inner pouch slow. Every act that moves an item says its cost
before it runs, as every act already does (verbs.md, the check's cost),
and the interface shows it on the button.

## 6. Hands and grips

**Hands** come from the body plan (as version 1): each part with the
`manipulate` function and not severed or broken is a hand. A hand's slot
number is the part's index in the plan, so a human has two hands, a drone
one and a four-armed alien four. An item held is at
`Location{wielded, holder: the being, slot: the hand}`; an item held in
two hands is at the first hand's slot and marks the second as busy (ours).

**Primary hand:** each being has one (a body plan field, `primary`,
default the right arm; ours). The **ambidextrous** quality has no primary
hand: both work as primary. It is a flag on the being from its species or
background, not one of the personality traits of
[behaviour.md](behaviour.md) (ours; Jesse called it a trait, and
sqgame's traits are personality dimensions; accepted with the spec).

**Grips** (Jesse, 2026-12-24):

| Grip | Hands | Rule |
| --- | --- | --- |
| one hand | one | any item with `hands: 1`; each hand holds its own (his example: a flashlight in one, a short pipe in the other) |
| both hands | two | an item with `hands: 2`; or a one-handed item held in both for a better grip (ours: +1 to its melee total) |
| two-handed in one | one | an item with `hands: 2` in the primary alone (his words: "A rifle could generally require two hands but be used with only the primary But what they can threaten a hit drops. their effective range drops."): its `one_hand` block says how much (ours: `accuracy` penalty, `reach` or `range_increment` lost, AP added; integers) |

**The off hand** (Jesse, 2026-12-24: "worse unless proficiency or
ambidextrous trait. Light weapons function a little better in the
offhand. And weapons and gear designed to work in the offhand reduce
penalties to the action."; light weapons: "Smaller penalty"):

```text
off_hand penalty (ours, placeholders):
  accuracy  -2, AP +20%    an ordinary weapon or tool
  accuracy  -1, AP +10%    a light one (wield.light)
  then the item's own off_hand block cuts these (a parrying dagger,
  a buckler, a tactical light: accuracy +1, AP -10%)
  none at all: the being has the off-hand proficiency or is ambidextrous
fists and kicks: the same from either side
```

**The grip is state, changed by acts** (his words: "some items need to be
wielded in two hands, but could be moved to an offhand while the agents
opens a door. So an agent cought on the same turn by a trap has the
appropriate state."): an act that needs a free hand (open, close, pick
up, take, use) while both hands hold a two-handed item first shifts it to
one hand. The shift is part of the act, its cost added to the act's (ours:
10 AP), and leaves the item at the two-handed-in-one grip. Moving back to
both hands is an act of its own (`regrip`, 10 AP, ours) that the player
makes or skips; a mind makes it when it next has points. Anything that
happens between, a trap, an attack, a fall, meets the one-handed grip:
the rifle at its `one_hand` penalty, one hand less for reactions.

**Losing a hand:** a severed or broken arm drops what it held to the
ground (Caves of Qud's rule); an item held in both falls back to the
two-handed-in-one grip if the other hand still works.

## 7. Held items take hits

Jesse (2026-12-24): "So the flashlight or smart phone in an agents
offhand can be damaged when appropriate." A hit on an arm meets what that
hand holds first, as worn armour is met: by a share of the part (ours: a
held item covers 300 per-mille of its arm, a two-handed one 300 of each).
The item takes the damage against its SDC and DR ([damage.md](damage.md));
a sensitive item (a phone) breaks past its DR. A block or parry with a
held item damages it too. A fall damages what both hands hold (ours).

## 8. Wearing

- **Layers** (CDDA's, ours): skin-tight, normal, outer, strapped. A
  part's armour is hit outermost first ([damage.md](damage.md), section
  5).
- **Coverage:** whether a hit on a covered part meets the armour is
  chosen by its `coverage` share, as the hit's body part is (chance as an
  aggregator, [resolution.md](resolution.md), section 1; ours).
- **Covers** names part ids; a wearer whose body plan lacks one of them
  can't wear it (ours: armour made for a biped doesn't fit a dog).
- **Sides** (new, CDDA's `sided`): an item with `"sided": true` covers
  one of a pair of parts (a watch, a knee pad); `covers` names the left
  part and the wearer picks the side. `change_side` moves it to the
  other (ours: 25 AP). The body plan says which parts pair (a new
  `pair` field on parts; ours).
- **Time to put on and take off** (Jesse, 2026-12-24: "Putting on a full
  riot suit should be more an activity then an action, taking several
  turns."): from the item, `don_ap` and `doff_ap` in the `armour` role
  (ours: default 25 per covered part plus 10 per kilogram). Over a turn's
  points it runs as an activity, cancellable like CDDA's; a cancelled
  donning leaves the item in hand, a cancelled doffing leaves it worn.
- **Under an outer layer** (Jesse, 2026-12-24, "Game handles it"):
  putting on an item under one already worn on the same parts takes the
  outer items off, puts the new one on and the outer ones back, as one
  activity whose total time is shown first. Cancelled halfway, what is
  off stays off (ours).
- **Encumbrance** adds up per part (ours): each 10 on the arms is -1 to
  melee and ranged totals; each 10 on the legs is -1 to dodge and adds 10
  per-mille to step costs. New: a worn pocket's contents add
  `volume_encumbrance` per litre (ours: 1 per litre at 1000) to the parts
  the item covers.

## 9. Loadouts

Jesse (2026-12-24, "This sprint"): a loadout is a named set the player
(or a mind) saves:

```json
{ "name": "rifle ready",
  "hands": [ { "item": 41027, "grip": "both" } ],
  "put_away": { "41031": { "holder": 41002, "pocket": 1 } } }
```

`hands` says what each hand holds and how; `put_away` says where each item
now in hand goes when the loadout is switched in (else best fit). Items
are named by world id; an item that is gone is skipped with a message.
Switching runs every move as one activity, its total cost (the sum of
each move's reach and wield cost) shown before it starts; cancellable. A
loadout can be bound to a swipe key ([hud.md](hud.md)). Saved with the
being (ours).

## 10. The action list

One function, `item_actions(being, item)`, gives every verb the item
offers here and now, each with its cost or its reason for refusal (the
verbs' checks, [verbs.md](verbs.md)): wield (each grip and hand it can
take), unwield, put away, move to (each pocket and hand, section 4),
wear, take off, change side, drop, reload, unload, throw, regrip. Verbs
of systems not built yet (eat, read, mend, disassemble) join when their
sprints come. The look pane's cards, the inventory and the agents' minds
all read it, so the player and an agent see the same choices.

## 11. Carrying

Every item is in exactly one place: on a grid, in a pocket, worn, held
(design note 8; new: version 1's engine let a being carry items loose,
with no pocket). Total weight against carry weight
([attributes.md](attributes.md), section 3): over it, each tenth over
costs 10 action points per turn (ours); over twice the limit the carrier
can't move.

## 12. Saving

Version 2 changes saves (save-format.md's migration): an item carried
loose by a being moves to the best-fit pocket (section 4), else a free
hand, else the ground at the being's cell, with a line in the load log.
Pocket rules, loadouts and the primary hand are saved with the item or
the being. No item is lost.

## 13. Tests

Version 1's:

- Pocket limits on table cases: a 400 mm rod refuses a bag whose
  `max_length_mm` is 300; a 3 l bag refuses 4 l of things.
- No cycles: a bag can't go into itself or into a pouch inside it.
- Stacks split and merge without losing count; damaging one item from a
  stack of ten leaves nine in the stack and one apart.
- A soft bag's volume grows with its contents; a rigid jar's doesn't.
- Reloading a magazine moves rounds from an ammo stack, and the gun fires
  that ammunition's damage.
- Armour made for a biped refuses a quadruped; a two-handed weapon
  refuses a wielder with no working arm.
- Every loaded item resolves to materials whose portions add to 1000.

New:

- Best fit: a knife picked up goes to the empty sheath over a trouser
  pocket; an empty pistol holster refuses a can; a `manual` pocket is
  never filled by a pickup; the same state always picks the same pocket.
- Reach: a pouch inside a carried backpack costs 25 more than the same
  pouch worn.
- Hands: a four-armed being holds four items; a drone holds one; a
  severed arm drops its item.
- Grips: a rifle in the primary alone has its `one_hand` penalty; opening
  a door with a rifle in both hands shifts it, and a trap fired before
  the regrip finds it one-handed.
- Off hand: a pipe in the off hand costs more AP than in the primary; a
  light knife less than the pipe; the same pipe with the off-hand
  proficiency, or an ambidextrous being, costs the same in both.
- Held items: a phone in the off hand breaks when that arm takes a hit
  past its DR.
- Wearing: a watch changes side; a shirt under a riot suit costs the
  suit off, the shirt on and the suit on, in one activity; cancelled
  halfway, the suit stays off.
- Loadouts: switching costs the sum of its moves; a missing item is
  skipped.
- Saves: a version 1 save with loose items loads with every item in a
  pocket, a hand or on the ground, none lost.

## 14. Versions

Version 1: accepted 2026-12-23. Version 2 (accepted 2026-12-24): pockets by
number and their rules, best fit, reach time, hands and grips, the off
hand, held items hit, sides, donning time, layering, loadouts, the action
list, one place for every item; its save migration (section 12). Adding a
role or a pocket type raises the version; a change to the `Item`
component's fields gives its save migration.

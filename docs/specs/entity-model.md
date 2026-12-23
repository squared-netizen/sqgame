# Entity model

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept entity model"),
including the parts marked ours. Sprint 3. Design notes 7, 13, 28;
the footprint from Jesse's large-entity note (2026-12-22). Parts marked
"ours" are our proposals.

Everything in the world that is not terrain or furniture is an entity:
objects, creatures and agents, in one store. This spec fixes the store,
the ids, the components, bodies, footprints and how an entity sits on a
grid. Attributes, skills, items and minds have their own specs
([attributes.md](attributes.md), [skills.md](skills.md),
[items.md](items.md), [behaviour.md](behaviour.md)).

## 1. Ids

- **Handle:** a 32-bit slot index and a 32-bit generation, for fast
  access inside one session (GridWorld). A handle goes stale when its
  entity is destroyed; using a stale handle is an error the store reports.
  Handles are never saved (ours).
- **World id:** a 64-bit integer, given once and never reused in a save
  (note 7). History, relationships, the Cast, saves and summaries refer
  to an entity only by world id. 0 means none. The save keeps the next
  world id to hand out (ours).
- An entity keeps its world id across a grid change, a save and load, a
  change of detail level and a change of kind (section 3).

## 2. The store

One store for all three kinds (note 7, "One entity store"). Components
are plain structs in one dense array per component type, indexed through
the entity's slot (ours, GridWorld's way grown up). A system reads and
changes only the components it owns (note 7, section 5); others ask it.

Every entity has these, always:

| Component | Fields |
| --- | --- |
| `Identity` | world id, kind (object, creature, agent), template (the record it was made from, as an integer id), detail level |
| `Place` | exactly one of: on a grid (grid number, reference cell, facing), carried (the carrier's world id and pocket), worn or wielded (the wearer's world id and slot), installed (a vehicle part: the vessel grid, its cell and its place in the cell's stack) |

The single-place rule (GridWorld, note 8): an entity is in exactly one
place. Moving it is one operation that removes it from the old place and
adds it to the new; nothing can see it in both or neither. A rider in a
vehicle is on the vehicle's own grid, in the seat's cell
([vehicles.md](vehicles.md), section 1).

Components by kind (Sprint 3 set; later sprints add more):

| Component | Object | Creature | Agent | Spec |
| --- | --- | --- | --- | --- |
| `Item` (kind, count, charges, grade) | items | | | [items.md](items.md) |
| `Resist` (SDC left, DR and ER per type, sensitive) | yes | worn and natural armour | same | [damage.md](damage.md) |
| `Contents` (pockets) | containers | carried things | same | [items.md](items.md) |
| `Body` (parts, layers, injuries, wounds) | corpses | yes | yes | section 4 |
| `Pools` (HP, PDC, Focus, Stamina, Energy, Mana) | | yes | yes | [attributes.md](attributes.md) |
| `Sheet` (attributes, skills, proficiencies) | | yes | yes | [attributes.md](attributes.md), [skills.md](skills.md) |
| `Conditions` (status effects, stacks, timers) | | yes | yes | section 5 |
| `Actor` (action points, stance, reactions) | | yes | yes | [verbs.md](verbs.md) |
| `SimpleMind` | | yes | | [behaviour.md](behaviour.md) |
| `Mind` | | | yes | [behaviour.md](behaviour.md) |
| `Vehicle` (part grid, heading, velocity) | vehicles | | | [vehicles.md](vehicles.md) |

## 3. Kinds and their changes

- **Object, creature, agent** (note 7). An agent is a creature whose
  `SimpleMind` was swapped for a `Mind` (Jesse, 2026-12-22: "In code it
  should be as aimple as swapping out one mind type for another."). So a
  raise is: remove `SimpleMind`, add `Mind`, set the kind. Body, sheet and
  world id stay.
- **Death:** a creature or agent whose HP reaches 0 becomes an object (a
  corpse). It keeps its world id, its `Body` with every injury, and its
  carried and worn things; it loses `Actor`, `Pools`, the mind, and stops
  acting (note 7). A dead agent's Mind is not kept on the corpse; its
  world id stays in history (ours).
- An agent never becomes a creature (note 7).

## 4. Bodies

A body plan is a record (kind `body_plan`):

```json
{
  "kind": "body_plan",
  "id": "humanoid.biped",
  "parts": [
    { "id": "torso", "size": 360, "functions": [ "breathe" ],
      "layers": [
        { "layer": "skin",  "material": "skin",  "thickness_mm": 2 },
        { "layer": "flesh", "material": "flesh", "thickness_mm": 30 },
        { "layer": "bone",  "material": "bone",  "thickness_mm": 10 },
        { "layer": "organs","material": "organ", "thickness_mm": 100 } ],
      "vital": true },
    { "id": "arm.left", "attached_to": "torso", "size": 80,
      "functions": [ "manipulate" ], "layers": [ "..." ] }
  ]
}
```

| Field | Meaning |
| --- | --- |
| `parts[].id` | the part's id inside the plan |
| `attached_to` | the part it hangs from; severing a part takes everything below it (ours) |
| `size` | its share of the body's target area, per-mille; the shares add up to 1000 (ours, for hit location) |
| `functions` | from a fixed engine list: `manipulate`, `walk`, `see`, `hear`, `breathe`, `think`, `grip`, `fly`, `swim` (ours; a part without `walk` can't carry walking) |
| `layers` | up to four, in Jesse's order: skin, flesh, bone, organs (2026-12-22, "Four"); each a material and an integer thickness |
| `vital` | a hit here counts as a vital strike option for called attacks (note 10) |

- **No hit points on parts** (Jesse, "Per creature"). A part holds its
  injuries and wounds (section 5) and, for each layer, its state: intact,
  cut, broken (bone), severed (the whole part), burnt (ours).
- **Cybernetics** are parts or layers made of synthetic materials, added
  or replacing a part, with their own functions and a draw on the Energy
  pool (Jesse, 2026-12-22, cybernetics in the first slice; ours for the
  shape).
- A species record (kind `species`) names its subtype (Jesse's eight
  types with granular subtypes, [attributes.md](attributes.md)), its body
  plan, size class, attribute ranges, senses, simple behaviour and life
  stages (note 7, section 4).

## 5. Injuries, wounds and conditions

Jesse's pointwells (2026-12-22): HP and PDC are pools on the creature;
injuries and wounds sit on body parts.

- **Wound:** added to the hit part when one hit's damage to PDC is above
  the wound threshold. Treated with basic skill or first aid; can become
  infected; recovers fairly quickly.
- **Injury:** added to the hit part for every instance of HP damage, and
  every one adds an `Injured` condition; they stack (his words, "every
  instance grants another"). Injury kinds per part: bruised, cut, broken,
  severed (note 10). An injury keeps its own injury and pain debuffs until
  healed or treated with a higher skill.
- **Bleed:** an ongoing injury that takes from PDC each turn; once PDC is
  empty it drains HP as one ongoing injury until treated ("One injury").
- **Conditions** are records (kind `condition`) with integer effects on
  attributes, pools and action points, a stack count and a duration in
  turns or "until treated" (ours). Injured, Wounded, Bleeding, Pain,
  Fatigued, Exhausted, Mental fog and Infected are engine conditions every
  universe has (ours, from note 29's pools and Jesse's pointwells).

## 6. Footprint

Jesse (2026-12-22): "The tile grid needs to be able to handle entities
larger than a single square like tabletop games do."

| Size class | Footprint (cells) | Example |
| --- | --- | --- |
| tiny | 1 by 1, and up to 4 may share a cell (ours) | a rat |
| small | 1 by 1 | a dog |
| medium | 1 by 1 | a person |
| large | 2 by 2 | a horse |
| huge | 3 by 3 | an elephant |
| gargantuan | 4 by 4 or more, set by the species | a whale |

- **Reference cell:** the north-west cell of the footprint at facing 0
  (ours). The footprint turns with the entity's facing only for entities
  that are not square (a species may give a footprint as a list of cells,
  ours); square footprints don't turn.
- **Height:** in levels, 1 unless the species says more; only things
  taller than a storey (a storey is 3 m) cover more levels.
- **Per-cell index:** the map keeps, for each cell, the handles of every
  entity whose footprint covers it (Cogmind's way; map-model.md, section
  5: entities are not in cells). A cell holds at most one entity of small
  size or larger, plus up to four tiny ones and any number of lying
  objects (ours).
- **Squeezing:** a mover can pass a gap one size class smaller at extra
  cost (double the step's action points, ours); two classes smaller is
  blocked.
- **Area effects** hit a large entity once, not once per cell (note 7).

## 7. On a grid, and crossing grids

- An entity on a grid is on exactly one grid (map-model.md, section 3).
- **Crossing** happens three ways, all from map-model.md: a trigger with a
  move effect (a hatch, stairs to another map), a boarding rule a
  vessel's data names, and any opening in a vessel's outer cells (a door
  open to the outside or a hull breach). The engine finds the cell on the
  other grid from the vessel's placing ([vehicles.md](vehicles.md),
  section 6) and moves the entity in one operation, so it is on one grid
  before and after.
- A crossing is a step like any other: it costs the step's action points
  and can be blocked if the far cell is blocked.

## 8. Detail levels

Full in the bubble, summary outside it, counted at higher scales (note
7, 28). Sprint 3 builds full and summary; counted comes with the level
records (system 28, later).

- **Summary** (ours): world id, template, kind, place (grid number and
  cell, or carrier), HP and PDC, injuries as kinds and parts, a digest of
  carried things (each as template and count), and the mind's tier and
  domain. Under 256 bytes for an entity with fewer than 16 carried
  stacks (note 7's budget).
- **Full to summary** when the entity leaves the bubble; **summary to
  full** when it enters, rebuilt and caught up (note 28). Cast members are
  never counted away (note 31).

## 9. RAM budget

From note 7, measured in Sprint 3: an object in the bubble under 200
bytes plus its contents; a creature under 2 KB with its body; an agent
under 16 KB with its Mind, without memories and ties (Sprint 9 adds
those); a summary under 256 bytes.

## 10. Saving

Entities are saved per save region in `entities/<grid number>/<rx>.<ry>.bin`
(save-format.md), each component with its own serialiser and version
(note 15). A carried entity is saved with its carrier's region (ours).

## 11. Tests

- A world id survives a grid crossing, a save and load, a full to summary
  to full round trip and a raise from creature to agent.
- The single-place rule: after any sequence of pick up, drop, wear,
  board and cross, every entity is in exactly one place.
- A stale handle is refused after its entity is destroyed and its slot
  reused.
- A creature killed by a cut becomes an object whose body shows the cut
  through its layers.
- A large (2 by 2) entity is in the index of all four cells, can't enter a
  1-cell corridor, squeezes through a 1-cell door at double cost if it is
  large and not huge, and is hit once by an explosion covering it.
- An entity walks through a hull breach from a ship onto local space and
  is on one grid before and after.
- A summary of an entity with fifteen carried stacks is under 256 bytes.

## 12. Versions

This is entity model 1. Each component has its own version in the save
(save-format.md, section 4); a change to a component's fields raises it
and gives a migration.

# Damage types and armour

Version 1. Status: accepted 2026-12-23 (Jesse, "accept and fix", with the
brick example fixed), including the parts marked ours. Sprint 3. Design notes 10, 7, 8, 3;
Jesse's pointwells (`docs/research/pointwells-notes.md`). Parts marked
"ours" are our proposals.

What a hit does once it lands: damage types, penetration against
resistance, armour, the pools of living things, objects and terrain, and
what passes through. How a hit lands is [resolution.md](resolution.md).

## 1. Damage types

Jesse (2026-12-22): DR "Per damage type with ER energy resistance
applying to non physical damage events", split per type ("Both split").

| Class | Types (engine) | Resisted by |
| --- | --- | --- |
| physical | bash, cut, stab, ballistic | DR of that type |
| energy | heat, cold, electric, laser, radiation, acid | ER of that type |

Acid counts as energy here, so suits and coatings resist it with ER
(ours). Laser is its own type so an insulated suit can stop electricity
without stopping a laser (the example in the pointwells notes). A
universe may add types to either class (note 10, extension); each added
type names its class.

## 2. A damage instance

| Field | Meaning |
| --- | --- |
| `type` | one damage type |
| `amount` | integer damage |
| `pv` | penetration value, integer, 0 or more |
| `lethal` | goes straight to HP (ballistic always; a critical, a vital strike, a called attack to the neck; Jesse) |
| `ongoing` | a bleed, burn or the like: always from PDC (Jesse) |

One attack can carry several instances (a flaming sword: cut and heat).

## 3. Resistance

Everything that can be hit has a `Resist`
([entity-model.md](entity-model.md), section 2):

| Field | Meaning |
| --- | --- |
| `dr` | an integer per physical type, 0 by default |
| `er` | an integer per energy type, 0 by default |
| `sdc` | structural damage capacity, current and maximum (objects and worn armour) |
| `sensitive` | breaks on any pass-through or any damage past its DR (Jesse, "Add it") |

**From materials** (ours, following "Keep 10x"): a material record gains
`dr` and `er` per type and `sdc_per_10mm`. An object's DR and ER are its
main material's; its SDC is `sdc_per_10mm * thickness_mm / 10`. So a
brick wall takes brick's DR from the brick material, and a 300 mm wall is
stronger than a 100 mm wall of the same brick by its SDC. Since each DR
point is a tenfold step ("Keep 10x"), materials between two steps, such as
wood and brick, may sit on the same DR and differ by `sdc_per_10mm`. A
record may set `dr`, `er` and `sdc` itself instead.

## 4. Penetration against one thing

Jesse's rule, "Point for point" (2026-12-22): effective DR = DR - PV,
never below -3.

| Effective DR | Damage to this thing | Carries on to what's behind |
| --- | --- | --- |
| 2 or more | `amount / 10^effective`, floored; 0 only marks it | nothing |
| 1 | `amount / 10` | nothing |
| 0 | `amount` | nothing |
| -1 | half (`amount / 2`) | the rest |
| -2 | a tenth (`amount / 10`) | the rest |
| -3 | a hundredth (`amount / 100`) | the rest, with PV `pv - dr - 3` |

- Shares are floored on the thing hit, and what carries on is the amount
  minus that, so no damage is made or lost in the split (ours).
- Above the cap, the leftover PV goes on: PV 5 against DR 1 hits at -3
  and carries PV 1 (note 10's table case).
- What carries on at -1 and -2 keeps PV 0 (ours: only the cap passes PV
  on, as the rule above says).
- A sensitive thing breaks on any pass-through, or any damage past its
  DR even of 1 point.

## 5. Against a living target

In order, for the body part the hit lands on (Jesse's pointwells; note
7):

1. **Worn armour,** each layer that covers the part, outermost first
   ([items.md](items.md), section 4). Section 4's rule against the
   layer's DR or ER. What the layer takes comes off its SDC; while its
   SDC lasts, nothing at effective DR 0 or more reaches the wearer.
   Damage beyond the layer's SDC carries on, and the layer breaks
   (ours). What passes through goes to the next layer in.
2. **Natural armour** (hide, chitin): DR and ER only, no SDC (Jesse). At
   effective DR 1 or more it divides the damage as section 4 says.
3. **The body** takes the damage in full (Jesse, 2026-12-23, "Full
   damage, then exit"). Past the cap (effective DR -3 against its natural
   DR) a projectile exits with PV `pv - dr - 3` and half the damage (ours
   for the half).
4. **Pools:** damage comes off PDC first; `lethal` damage comes off HP;
   `ongoing` always off PDC. When PDC is empty, damage comes off HP
   (Jesse).
5. **Marks on the body** ([entity-model.md](entity-model.md), section 5):
   a hit above the wound threshold to PDC adds a wound; every instance of
   HP damage adds an injury and an Injured condition; injuries stack.

## 6. What a hit does to tissue

The injury kinds are note 10's (bruised, cut, broken, severed). The rules
below say which injuries a hit can leave; when more than one fits, chance
picks among them, weighted toward the worse ones as the hit's tier rises
(Jesse, 2026-12-23: chance picks "The injury"; ours for the weights). For
Sprint 3 (ours):

- **bash** that reaches HP bruises the part; one hit of more than twice
  the wound threshold to HP breaks its bone layer.
- **cut, stab, ballistic** that reach HP cut through skin and flesh; a
  stab or ballistic HP hit of more than the wound threshold reaches the
  organ layer too, and on a part with organs starts internal bleeding.
- **severed:** a cut critical whose HP damage is a quarter of the
  creature's HP maximum or more severs a limb (a part with no organs).
- **energy** types burn the skin layer (heat, cold, acid, laser) or
  stop a cybernetic part for a number of turns (electric).
- Every cut and stab or ballistic HP hit adds a Bleeding stack.

## 7. Bleeding and other ongoing damage

- Each Bleeding stack takes 1 PDC at the start of the creature's turn
  (ours). When PDC is empty, the bleed drains 1 HP every 10 turns as one
  ongoing injury until treated (Jesse, "One injury").
- First aid stops stacks by its outcome band, 1 per band (ours).
- Fire fields deal heat as ongoing damage to what stands in them, by
  their intensity (note 3).

## 8. Objects and terrain

- An object's SDC falls by what it takes. Its condition follows note 7:
  intact, damaged (SDC below maximum), marked (a hit floored to 0),
  broken (SDC gone, or a sensitive object hit past its DR).
- **Terrain and furniture** keep their resistance in their records. A
  cell's SDC left is kept in a sparse damage layer beside the cells, only
  for damaged cells (ours), and the cell's state byte shows intact,
  marked, damaged or broken (map-model.md, section 5). A broken cell
  turns into the record's `broken_into` terrain or furniture.
- **A broken hull cell** opens the vessel to the grid outside
  ([vehicles.md](vehicles.md), section 6).

## 9. Explosions

Ours: an explosion has a centre, a radius in tiles, a blast (bash damage
and PV) and shrapnel (a count of ballistic projectiles with damage and
PV).

- Blast damage at distance `d` is `amount * (radius - d) / radius`,
  stopped by full cover. A large entity is hit once, at its nearest cell
  (note 7).
- Each shrapnel projectile flies a random direction out of the centre and
  hits the first thing on its line as a ranged hit with no roll
  ([resolution.md](resolution.md), section 5).

## 10. Tests

Note 10's table cases, run on objects: DR 2 against PV 1 divides by 10;
DR 3 against PV 1 divides by 100 and a 0 result marks; PV 3 against DR 2
splits 50/50; PV 5 against DR 1 hits at -3 and carries PV 1; a sensitive
object breaks on a 1-point pass-through; a fist (PV 0) never dents steel
(DR 2). And:

- The split never makes or loses damage: what the thing takes plus what
  carries on equals the amount, for every effective DR.
- PDC empties before HP; a ballistic hit reaches HP with PDC full; every
  HP hit adds one Injured condition; a bleed past empty PDC adds exactly
  one.
- Armour with SDC left takes a hit at effective DR 0 and the wearer takes
  nothing; once its SDC is gone the rest reaches the wearer.
- A brick wall takes the brick material's DR; a thicker wall of the same
  brick has more SDC and breaks after the hits its SDC predicts.
- A broken hull cell becomes its `broken_into` terrain and opens the
  vessel.
- An explosion's damage falls with distance by the rule, and a 2 by 2
  creature is hit once.

## 11. Versions

This is damage 1. Adding a damage type to the engine raises the version;
a universe adding its own doesn't.

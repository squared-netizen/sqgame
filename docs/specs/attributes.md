# Attributes, derived values and pools

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept attributes"),
with his scale, modifier and formulas, and the parts marked ours. Sprint 3. Design notes 29, 7, 10,
21; Jesse's core attributes (`docs/research/core-attributes-notes.md`),
pointwells (`docs/research/pointwells-notes.md`) and Focus and Stamina
notes (`docs/research/focus-stamina-combat-notes.md`). Parts marked
"ours" are our proposals, including every number in the formulas.

Every system that reads Strength, Speed, Focus or Perception uses this
table, so the player, an NPC and a creature with the same sheet get the
same numbers (note 29). Every value is an integer (Jesse, 2026-12-22).
Division is floor division (data-format.md, section 8).

## 1. Core attributes

Jesse's eight (2026-12-22), fixed in the engine: IQ, Will, Affinity,
Strength, Endurance, Dexterity, Beauty, Speed. Data can't add, remove or
redefine them (note 29).

- **Scale:** Jesse (2026-12-23): "0 to 30 for most creatures. above 30
  being considered extraordinary", and "10 average". So a score is an
  integer from 0 up; an ordinary adult human has 10; 30 is the top for
  most creatures, and a score past 30 is extraordinary (a cybernetic
  arm's Strength, a huge beast's). Most people fall between 3 and 18, as
  a 3d6 roll gives (ours, for generating people). Jesse added: "i should
  have started at 1 since zero is a special case and it would have made
  the math a little cleaner". We read that as the ordinary range starting
  at 1, with 0 kept only for the special case below, which is how this
  spec already works (our reading).
- **Zero:** Jesse (2026-12-23): "0 being incapacitated". A being whose
  current score falls to 0 is incapacitated in what that attribute
  covers (ours for the reading): Strength 0 can't lift or strike,
  Endurance 0 collapses, Speed 0 can't move or react, IQ or Will 0 is
  unconscious, Dexterity 0 can't use its hands.
- **Absent (ours):** an attribute a species doesn't have at all, such as
  a plant's IQ or a drone's Beauty, is marked absent rather than 0, so a
  plant isn't counted as incapacitated. A check on an absent attribute
  can't be made, and formulas read it as 10, its modifier 0.
- **Modifier:** `mod(s) = floor((s - 10) / 2)`, Pathfinder's rule
  (Jesse, 2026-12-23: "the function i believe is (score -10)/2", and,
  asked whether that or his earlier table, "the rule"). So 0 gives -5,
  8 gives -1, 10 and 11 give 0, 12 gives +1, 16 gives +3 and 30 gives
  +10. Every formula that adds an attribute to a check adds its modifier.
- **Potential and current:** the genome holds each potential, the sheet
  each current score (note 29). Current never passes potential except
  through a condition with a duration.
- **Bands:** each attribute has bands with words a universe phrases
  (Jesse's Affinity: slovenly, grubby, nondescript, charming,
  intimidating). The engine's bands (ours): 0 none, 1 to 5, 6 to 8, 9 to
  12, 13 to 15, 16 to 20, 21 to 30, and past 30 extraordinary (Jesse).

## 2. Size

Creature size is one of six classes ([entity-model.md](entity-model.md),
section 6), each with a size factor in per-mille (ours): tiny 250, small
500, medium 1000, large 2000, huge 4000, gargantuan 8000.

## 3. Derived values

Formulas are engine code; the constants in them are universe parameters
with these defaults, so a universe can tune a number but never the shape
of the formula (Jesse, 2026-12-22: universes supply parameters, never the
functions; ours to put the constants there).

| Value | Formula (defaults, ours) | Ordinary human | From Jesse |
| --- | --- | --- | --- |
| Hit points (HP) | `base + End + mod(End) * 2` | 22 (base 12) | Jesse, 2026-12-23: "Base + score + mod × 2", with the base set by the creature (12 for humans) |
| Personal damage capacity (PDC) | `base + End + mod(End) * 2 + Str + mod(Str) * 2` | 44 (base 24) | from Endurance and Strength; the base is Jesse's (24 for humans), adding both attributes is ours |
| Wound threshold | `End / 2` | 5 | from Endurance |
| Action points per turn | `Spd * 10` | 100 | "Action points can be x10" (2026-12-23) |
| Focus maximum | `Will * 10` | 100 | from Will, the mind's stamina |
| Stamina maximum | `End * 10` | 100 | assumed from Endurance (accepted with group 2) |
| Perception | `mod(IQ) + focus_mod` | 0 | modifier from IQ, falls as Focus falls |
| Sight range, tiles | `species sight * (10 + Perception) / 10` | 60 in daylight | from Perception and the body's senses |
| Hearing range, steps | `species hearing * (10 + Perception) / 10` | | same |
| Carry weight, grams | `Str * 4000` | 40,000 | |
| Walking speed, mm per turn | `1400 + mod(Spd) * 100` | 1,400 (1.4 m/s) | "a average human should move at average human speeds" |
| Running speed, mm per turn | `3500 + mod(Spd) * 250` | 3,500 (3.5 m/s) | same |
| Jump height, mm | `400 + mod(Str) * 50` | 400 | "add jump height and leap distance as derived attributes" |
| Leap distance, mm | `2000 + (mod(Str) + mod(Spd)) * 100`, doubled with a run-up | 2,000; 4,000 running | same |
| Energy maximum | from cybernetics fitted (each part adds its capacity) | 0 | the pool for implants |

- HP and PDC have at least 1.
- The bases are set on each species record, so body size enters through
  the base: a horse's is higher than a person's (ours; Jesse said "the
  creatures type as a base", and 12 for humans, a species).
- A step of 1 m costs `points per turn * 1000 / speed` action points, so
  an ordinary person spends 71 of their 100 on a walking step and 28 on a
  running step (ours, from Jesse's real-speed rule).
- **Reference** (Jesse, 2026-12-23): "a punch from a grown adult male is
  like 4 points of damage". The human fist in the first universe does 4
  bash, PV 0 (ours, with no dice since Jesse's "No dice").
- Jesse on the numbers here: "ok for the rest. we will tune them in
  play." So every default above is a starting point.
- Mana stays switched off until magic comes (Jesse, 2026-12-22); its row
  is left for that review.

## 4. Pools

HP, PDC, Focus, Stamina and Energy are pools: an integer current and
maximum (note 29). Each has bands (ours):

| Band | Current | `focus_mod` and the like |
| --- | --- | --- |
| full | half the maximum or more | 0 |
| strained | a fifth to just under half | -2 |
| exhausted | under a fifth | -5 |

`focus_mod` is the Focus band's number; `stamina_mod` the same for
Stamina. Jesse's attack value adds current Focus's modifier (note 10), so
a ranged attack adds `focus_mod` and a melee attack `stamina_mod` (ours,
since ranged attacks spend Focus and melee Stamina).

**Spending** (defaults, ours): a melee attack spends 5 Stamina; a ranged
attack spends 5 Focus; a step at a run spends 2 Stamina; slow thinking
spends Focus ([behaviour.md](behaviour.md), section 5); studying and
practising technical skills spend Focus, physical skills Stamina (Jesse).

**Recovering** (defaults, ours): Stamina and Focus each recover a tenth
of their maximum per minute (60 turns) in which they weren't spent, so an
empty pool is full after ten minutes of rest; sleep recovers both three
times as fast. PDC recovers 1 per hour of rest; HP only through healing and time,
by injury ([entity-model.md](entity-model.md), section 5).

## 5. The activity meter and tolerance

Jesse (2026-12-22): "a general activity meter tracks aggregate fatigue";
tolerance "comes from both and rusts with skills" and depends on life
stage.

- **Depletions:** each time Stamina or Focus reaches the exhausted band,
  the meter for that pool gains 1 (ours: the exhausted band, not 0,
  counts as depleted).
- **Tolerance** for each pool = attribute base + training + life stage
  shift (ours for the shape):
  - base: `End / 5` for Stamina, `Will / 5` for Focus (2 for an ordinary
    human);
  - training: the level of a hidden core skill, `conditioning` for
    Stamina and `concentration` for Focus, divided by 3, so it rises with
    practice and rusts like any skill ([skills.md](skills.md));
  - life stage: the species' stage shift for that pool.
- **Conditions:** when a meter passes its tolerance, Fatigued (Stamina)
  or Mental fog (Focus) begins; at twice the tolerance, Exhausted. Each
  condition lowers action points (Fatigued and Mental fog by 10,
  Exhausted by 30) and the matching pool's maximum by a fifth (ours).
- **Clearing:** a full sleep takes the meter back to 0 and ends the
  conditions; each hour of rest takes 1 off (ours).
- Jesse's examples, with these numbers: a scholar with Endurance 8 has
  Stamina tolerance 1 and is Fatigued on the second depletion; a spec ops
  soldier with Endurance 14, Will 13 and conditioning and concentration
  at 6 has tolerances 4 and 4 and keeps up with both.

## 6. Action points

- The budget renews at the start of the being's own turn (Jesse); points
  left when it stops acting pay for its reactions until then (note 6).
- Lowered by conditions: each Injured condition by 5, Pain by its stack,
  and the meter's conditions as section 5 says, never below 25 (ours, so
  a being can always crawl or react a little).

## 7. Creature types

Jesse (2026-12-22): "Eight types. Subtypes are granular, like Humanoid :
Human." The engine's eight types are humanoid, beast, avian, aquatic,
arthropod, plant and fungus, construct, and other. Subtypes are an engine
list too (note 29: the tree is fixed); species records name one. Sprint 3
builds the subtypes the first slice needs (ours): Humanoid : Human,
Humanoid : Android, Beast : Canine, Beast : Feline, Beast : Ungulate,
Arthropod : Insect, Construct : Robot, Construct : Drone, Other : Alien.

## 8. Life stages

From species data, "a short list of ints" (Jesse, 2026-12-22): each
stage is a start age in days, a shift for each core attribute and a shift
for each pool's tolerance (ours for the fields). A human's default
stages (ours): child (0), adolescent (12 years), adult (18), elder (65).

## 9. Tests

- `mod` matches the table for every score from 0 to 40.
- A being whose Speed falls to 0 can't act or react; a species with an
  absent IQ isn't incapacitated.
- Each derived formula at each attribute band, and monotonic checks: more
  Strength never lowers carry weight or PDC, more Endurance never lowers
  HP, PDC, Stamina or tolerance.
- The pool bands: 50 of 100 is full, 49 strained, 19 exhausted.
- Jesse's scholar is Fatigued on the second Stamina depletion; the spec
  ops soldier is not Fatigued after four of each.
- A universe that sets the HP constant to 3 gets 30 HP for an ordinary
  human; one that tries to change a formula's shape fails to load.

## 10. Versions

This is attributes 1. Changing a formula's default changes play but not
saves (saves keep current values, not formulas), so it raises the
version only when a save field changes.

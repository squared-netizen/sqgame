# Skills, proficiencies and outcomes

Version 1. Status: accepted 2026-12-23 (Jesse, "Seems fine"), with rust
starting after a month, and the parts marked ours. Sprint 3. Design note 29. Parts
marked "ours" are our proposals.

What a skill record holds, how a character's level is stored, how it
grows and rusts, and how a skill use reads as an outcome. How a check is
worked out is in [resolution.md](resolution.md).

## 1. Two kinds of skill

- **Core skills** belong to the engine's shared systems (crafting,
  combat, design, vehicle piloting, communication, stealth and the like).
  They always exist; a universe can only hide them (Jesse, 2026-12-22:
  "core skills can only be hidden, unless they wish to recompile the
  engine").
- **Universe skills** are added by a universe for its own content, and
  "would mostly add a qualitative scale to the success" (Jesse). They
  reach play through a generic skill check and as the skill a core
  system's function is told to use (Jesse, "both ways").

## 2. The skill record

Kind `skill`. A core skill's record exists in the engine's own base data;
a universe may set only `visible`, `name`, `description`, `bands` and the
texts (note 29, section 3), and the loader refuses anything else (ours).

| Field | Meaning |
| --- | --- |
| `id` | core skills use engine ids (section 4) |
| `name`, `description`, `category` | shown text |
| `visible` | `false` hides it everywhere it is shown; levels stay (note 29) |
| `attribute` | the core attribute whose modifier a check adds (ours: one per skill) |
| `kind` | `technical` or `physical`: which pool practice spends (Jesse, 2026-12-22) |
| `usable_when` | engine conditions that must hold (awake, has a free hand, a tool quality) |
| `specializations` | each with an id, a name and its own `visible` |
| `bands` | optional words per outcome band, replacing the engine's |
| `conceals_failure` | `true`: a failed result isn't shown as failed (Jesse's interrogation) |
| `theory_text`, `practice_text` | level descriptions, as CDDA's |

## 3. A character's skills

A small sorted array of entries for skills above zero (note 29):

| Field | Width | Meaning |
| --- | --- | --- |
| skill | 16 bits | integer id |
| specialization | 8 bits | 0 for none |
| theory | 8 bits | level 0 to 10 (ours: CDDA's range) |
| practice_xp | 32 bits | experience; the practice level comes from it |
| last_used | 32 bits | the day, for rust |
| peak | 8 bits | the highest practice level reached |

- **Practice level** from experience (ours): the highest level `L` with
  `practice_xp >= 100 * L * L`, so level 1 needs 100, level 5 needs
  2,500 and level 10 needs 10,000.
- **Theory caps practice:** practice can't pass theory + 2 (ours, so
  doing teaches a little past what was read; note 29 says theory sets the
  cap).
- **Attribute modifiers are the base** (Jesse, 2026-12-23: "Attribute
  modifiers act as skill bases and raw talent. So the skills act
  accordingly."). A check adds the skill's attribute modifier and its
  level, so an untrained being still acts on its talent alone, and a
  talented one starts ahead. We read "raw talent" as that base only;
  talent doesn't change how fast a skill is learned unless Jesse says so.
- **The level a check adds** is the practice level, or the
  specialization's if the check names one and the character has it, plus
  1 (ours, so a specialist does a little better at their own field).

## 4. Core skills in Sprint 3

The ones Sprint 3's systems call (ours; later sprints add the rest of the
core list):

| Id | Kind | Attribute | Specializations |
| --- | --- | --- | --- |
| `melee` | physical | Dexterity | unarmed, blades, blunt, polearms |
| `marksmanship` | technical | Dexterity | pistols, rifles, heavy, energy |
| `throwing` | physical | Dexterity | |
| `dodge` | physical | Speed | |
| `driving` | technical | Dexterity | ground, water |
| `piloting` | technical | IQ | air, space |
| `first_aid` | technical | IQ | |
| `observation` | technical | IQ | |
| `conditioning` | physical | Endurance | (hidden) |
| `concentration` | technical | Will | (hidden) |

`observation` is the skill of noticing, beside the derived Perception
value ([attributes.md](attributes.md)); it has its own name so the two
aren't confused (ours). `conditioning` and `concentration` are the training part of depletion
tolerance ([attributes.md](attributes.md), section 5), so tolerance rusts
with skills as Jesse said. They are hidden by default.

## 5. Growing

- **Practice:** a skill use adds experience at the end of the act (note
  16): `1 + difficulty / 5` for a success, half that for a failure,
  none for an outcome of 0 (ours: wasted effort teaches nothing).
- **Spending a pool:** each experience point from practice spends 1
  Focus for a technical skill or 1 Stamina for a physical one (Jesse,
  2026-12-22: studying technical skills spends Focus, physical skills
  Stamina; ours for the rate).
- **Theory** rises by reading or being taught, by the record that teaches
  it (a book item names a skill and a level; Sprint 3 needs only the
  field).

## 6. Rust

Always on, in every universe (Jesse, 2026-12-22, "Always on").

- After a month without using a skill (Jesse, 2026-12-23: "rust should
  start after 1 month unused"; 30 days of game time, our reading), it
  loses 1 per-mille of its experience a day, at least 1 point (ours). It never falls below the
  experience of half its peak level (ours, so years away still leave
  some skill: a level 8 marksman never drops under level 4).
- Theory doesn't rust (our assumption, accepted with group 2).

## 7. Outcomes

Every skill use resolves to a signed integer outcome (Jesse,
2026-12-22): positive is success, negative failure, and 0 "means nothing
happended, wasted effort, not failure not success". Bands of three:

| Outcome | Band | Words (engine default) |
| --- | --- | --- |
| 13 and up | 5 | legendary |
| 10 to 12 | 4 | masterful |
| 7 to 9 | 3 | excellent |
| 4 to 6 | 2 | clean success |
| 1 to 3 | 1 | partial (Jesse) |
| 0 | 0 | nothing happened, effort wasted (Jesse) |
| -1 to -3 | -1 | botched (Jesse) |
| -4 to -6 | -2 | failed, with a cost |
| -7 to -9 | -3 | disastrous |
| -10 and below | -4 | catastrophic |

The band is `(|outcome| + 2) / 3` with the outcome's sign, capped at 5
and -4. This gives the same bands as note 29's formula, which truncates
toward zero, but uses only the floor division every other rule uses
(data-format.md, section 8; ours, so the engine has one rounding rule).
The draft words above Jesse's are his to rename.

## 8. Proficiencies

Kind `proficiency` (note 29, CDDA's): an id, an optional skill,
prerequisites, time to learn in turns, and the penalties when missing:
a time factor in per-mille (1500 to 5000) and an outcome penalty. Sprint
3 needs the record and the check; combat maneuvers name proficiencies
([resolution.md](resolution.md), section 6).

## 9. Tests

- Every core skill id exists after loading a universe that hides it, and
  a save made before hiding keeps the level.
- A universe that adds a skill sees it in a generic check; one that tries
  to change a core skill's `kind` fails to load.
- Practice levels from experience on table cases (99 is level 0, 100 is
  1, 9,999 is 9).
- Practice stops at theory + 2.
- A month unused loses the expected experience, and a long absence stops
  at the floor.
- Band of every outcome from -15 to 15 matches the table.

## 10. Versions

This is skills 1. A character's skill entries are saved with their own
component version.

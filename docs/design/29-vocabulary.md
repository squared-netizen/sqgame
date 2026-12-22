# 29. Skills, attributes, creature types and action verbs

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 29 in the plan's Sprint 1.

The engine's fixed vocabulary: the words every universe, campaign, add-on
and system uses to describe what a body can do, what a mind knows and what
an actor can try. Entities (7), the agent model (21), crafting (11), the
design skill (30), combat (10) and the game loop (16) all read it.

## 1. Jesse's vision

> All skills, core attributes, derived attributes, creature types,
> subtypes, etc. will be hard coded into the game engine. as well as the
> action verbs; much like CDDA and similar roguelikes. Some things like
> skills can be added, hidden or changed, things like core attributes will
> be stable. (2026-12-21)

> The design skill, is a skill. in what state the skill can be used will
> be defined in the skills definition. This one is an invariant.
> (2026-12-21)

> Agents have attributes, a Mind abstraction. They are made of three main
> things a genome, this is a string containing all the creatures attribute
> potentials and current scores; [...] and knowledge, skills, abilities,
> proficiencies. (2026-12-20)

And from the HUD sketch: the character sheet shows stats, conditions,
skills and traits; status shows stamina, mana and energy.

> iq / will / affinity / strength / endurance / dexterity / beauty /
> speed [...] affinity is a characters "it" factor, it has qualitative
> values, like intimidating, charming, nondescript (for middle scores) low
> affinity is like slovenly, grubby, slouching posture, etc. (2026-12-22;
> kept whole in `docs/research/core-attributes-notes.md`)

> Preception is a derived attribute. Like focus and stamina. Perception
> is dynamic, it changes as the agents focus decreases. Focus is the
> stamina of the mind. While the weight or score or modifier (to use a
> tabletop term)for perception bcomes from iq, thenfocus attribute is
> derived from will. dexterity is the hand eye coordination attribute.
> [...] Also i want all values that can reasonably be represented as such
> to be integers. (2026-12-22)

## 2. What exists

**CDDA** (read from its source, `master`, 2026-12-22):

- Four core stats, each with a maximum and a current value
  (`str_max`, `dex_max`, `int_max`, `per_max` in `src/character.h`). They
  are C++ fields, not data. Body part hit points, carry weight, speed and
  most derived numbers are computed from them in C++.
- 28 skills in `data/json/skills.json` (social, computers, health care,
  mechanics, traps, driving, swimming, fabrication, cooking, tailoring,
  survival, electronics, the weapon skills, dodge, chemistry and others).
  Each has a name, a description, a display category, a sort rank, and
  two sets of level descriptions: **theory** (what you know) and
  **practice** (what you can do). `src/skill.h` keeps tags, required traits
  and a time-to-attack curve. So CDDA's skill list is data, but the engine
  looks many of them up by id in C++ (the dodge and weapon skills, for
  example), which makes those ids fixed in practice.
- **Proficiencies** (`data/json/proficiencies`): narrow expertise beside
  skills, with a time to learn, prerequisites forming a graph, and
  penalties to time (typically 1.5x to 5x) and failure when missing.
  Recipes name the proficiencies they use.
- About 153 action ids in `src/action.h` (`enum action_id`), from moving
  and waiting to wield, wear, reload, unload, fire, throw, craft, sleep and
  the debug menu. They are C++; key bindings and menus are data.
- Creature size is a five-step C++ enum (`creature_size`: tiny, small,
  medium, large, huge); species are JSON, and a monster type lists the
  species it belongs to (`src/mtype.h`).

**Other games and systems** (from general knowledge; worth a closer read
when this note is accepted):

- GURPS: four attributes (ST, DX, IQ, HT) and secondary characteristics
  derived from them (HP, Will, Perception, Fatigue Points, Basic Speed).
  Its players praise how few attributes there are and how much the
  skills do.
- Caves of Qud: six attributes (Strength, Agility, Toughness,
  Intelligence, Willpower, Ego). Ego carries the social side.
- Dwarf Fortress: six physical and thirteen mental attributes and over a
  hundred skills. Players enjoy the depth but find the attributes opaque,
  because few are shown with their effects.
- Fallout's SPECIAL: seven attributes, each tied to a few skills. Charisma
  is famous as the one players dump.

**What players and developers say** (CDDA's forums and issue history, from
general knowledge): skill rust was disliked enough to become optional;
proficiencies were welcomed for making crafting skill mean something but
criticised when their penalties felt hidden; the split of theory and
practice is little noticed in play but useful to authors.

## 3. Responsibilities

The engine owns:

- **Core attributes:** Jesse's eight (IQ, Will, Affinity, Strength,
  Endurance, Dexterity, Beauty, Speed). Never added or removed by data.
- **Derived attributes:** computed from core attributes, body state, skills
  and equipment by formulas written in the engine.
- **System skills:** every sqgame universe has the same core systems
  (crafting, combat, design, vehicle piloting, communication, stealth and
  the like; stealth named 2026-12-22), and the skills tied to them are
  invariant: they always exist,
  even when a universe hides them (Jesse, 2026-12-22). Hiding is the most
  data can do to them; changing one (renaming it, retuning how it grows)
  is an engine change made by recompiling (Jesse, 2026-12-22: "core
  skills can only be hidden, unless they wish to recompile the engine").
- **Core traits:** a short list of personality trait dimensions fixed in
  the engine (Jesse, 2026-12-22, "Short fixed list"; note 21), hidden or
  added to by a universe as skills are.
- **Universe skills:** skills a universe adds for its own content, read by
  its recipes, events and dialogue; data may add, hide and change these.
  Jesse's example (2026-12-22): law enforcement and criminal skills for a
  neo-noir detective game where a generic deduction skill is not enough.
  An added skill "would mostly add a qualitative scale to the success": a
  result read as words (for example botched, partial, clean, masterful)
  rather than only a number. It reaches play both ways (Jesse,
  2026-12-22): through a generic skill check, and as the skill a core
  system's resolution function is told to use (a weapon, recipe or
  dialogue act naming it).
- **Outcomes:** every skill use resolves to a signed integer outcome,
  positive for success and negative for failure, read through bands of
  three with words (Jesse, 2026-12-22: 1 to 3 partial, -1 to -3 botched,
  and "the bands continue"; 0 "means nothing happended, wasted effort,
  not failure not success. Think failure but without consequences").
  Draft names for the bands he has not named, for him to change:

  | Outcome | Band | Reads as |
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

  The band is (outcome + 2) / 3 for positive outcomes and (outcome - 2) / 3
  for negative ones, in integer division that truncates toward zero (as
  C++ does), capped at 5 and -4, so the arithmetic stays in integers. A universe may give a skill its own words for each band.
- **Concealed failure:** a skill's definition can say that failure is
  hidden from the player, who then gets a result, not a score (Jesse's
  interrogation example: a failed interrogation does not say it failed;
  what the suspect says may simply be false).
- **Specializations:** a skill can have specializations (Jesse's
  Engineering: Nuclear, Spellcraft: Invocation), each hidable on its own,
  so a universe shows only what its genre needs.
- **Resolution functions are invariant:** the engine functions that turn a
  skill and its circumstances into a result (how effective an attack, a
  defence, a craft, a design or a manoeuvre is) are the same in every
  universe. An action calls its system's resolution function with its
  parameters; data supplies the parameters, never the function.
- **Proficiencies:** data, like CDDA's, under a skill or standing alone.
- **Creature types and subtypes:** a fixed tree. Species and individual
  creature kinds are data placed under a subtype. Jesse (2026-12-22),
  "Eight types. Subtypes are granular, like Humanoid : Human.": the eight
  top types are humanoid, beast, avian, aquatic, arthropod, plant and
  fungus, construct (robots and machines) and other (a universe's own
  oddities); subtypes are fine-grained, such as Humanoid : Human.
- **Action verbs:** a fixed set of world verbs, each with its rules for
  when it is valid, its time cost and its effects. Key bindings, swipe
  keys and menus point at verbs; they are data (the HUD sketch).
- **Usable states:** each skill's definition says in which states it can
  be used. For system skills, the design skill among them, that rule is
  part of the invariant (Jesse, 2026-12-22).

It must never: let data change what a core attribute means, invent a verb
the engine has no code for, or let a hidden skill's level vanish from a
character (hiding is presentation, not deletion).

## 4. Data

Proposal for the shapes, each an engine type with a data record where
data may change it:

```text
CoreAttribute (enum, engine)   IQ, Will, Affinity, Strength, Endurance,
                               Dexterity, Beauty, Speed
AttributeScore                 potential (from the genome), current
AttributeBand (data per attr)  the words a score shows as, e.g. Affinity:
                               slovenly, grubby, nondescript, charming,
                               intimidating
DerivedAttribute (enum)        Jesse's: Focus (from Will; the mind's
                               stamina), Perception (modifier from IQ,
                               current value falls with Focus), Stamina
                               (assumed from Endurance); Mana (magic)
                               and Energy (cybernetics; not ER), each
                               switched on per universe (Jesse,
                               2026-12-22); Jesse's
                               pointwells (2026-12-22): hit points
                               (from Endurance and body size),
                               personal damage capacity (from Endurance
                               and Strength) and the wound threshold
                               (from Endurance); also carry
                               weight, moves per
                               turn (from Speed), dodge, sight and
                               hearing range (from Perception and the
                               body's senses)
Pool (Focus, Stamina)          integer current and maximum; spent by
                               acts, recovered by rest
SkillId                        interned id; base ids are engine constants
SkillDef (data record)         id, name, description, category, visible,
                               theory and practice level texts, learning
                               and rust constants, usable_when (conditions),
                               specializations, outcome bands (words per
                               band of three), conceals_failure (bool)
Outcome                        signed integer; band = words for its range
ProficiencyDef (data record)   id, skill (optional), prerequisites,
                               time to learn, time and failure penalties
CreatureType, CreatureSubtype  engine enums; data names species under a
                               subtype
Verb (enum, engine)            move, wait, pick up, drop, wield, wear,
                               take off, reload, unload, eat, drink, use,
                               activate, open, close, attack, fire, throw,
                               talk, give, craft, design, construct, read,
                               sleep, ...
```

RAM: a character's skills are a small sorted array of (id, theory,
practice, rust) for skills above zero, not a slot for every skill. Eight
attribute pairs fit in 16 bytes. The definitions are loaded once.

## 5. Inputs and outputs

- Reads: the universe's skill, proficiency and species records (system 1);
  body state and equipment (7, 8) for derived attributes.
- Gives: `attr(entity, a)`, `derived(entity, d)`, `skill(entity, s)`,
  `can(entity, verb, target)` (the verb's precondition check, used by the
  agent model's action interface), `usable(entity, skill)`.
- Writes: nothing outside a character's own sheet. Practice gains and rust
  are applied by the game loop after an action (16).

## 6. Equivalence classes and transitions

- **Attribute bands:** each score falls in a band with words a universe
  can phrase (Jesse's Affinity bands: slovenly or grubby when low,
  nondescript in the middle, charming or intimidating when high; which of
  the high words applies may depend on personality). Bands set ranges for
  derived values and what the character sheet and other characters see.
  Transitions: training and ageing move current toward or away from
  potential; current never passes potential except through an effect
  with a duration.
- **Pools (Focus and Stamina):** full, strained, exhausted. Transitions:
  acts spend them (hard thinking, watching, aiming spend Focus; exertion
  spends Stamina); rest and sleep restore them. Current Perception falls
  as Focus falls, by a rule in the engine. Jesse (2026-12-22;
  `docs/research/focus-stamina-combat-notes.md`): studying, practising
  and learning technical skills spends Focus, and practising and learning
  physical skills spends Stamina. Both have thresholds. Stamina can be
  emptied in one fight and recover, but emptying a pool again and again
  brings on conditions: fatigue and physical exhaustion from Stamina,
  mental fog from Focus. Time, these pools and metabolic needs (food and
  so on) together cap what a living being can reach, "providing a
  balance". Combat spends them too: ranged attacks spend Focus, melee
  attacks spend Stamina (10). A general activity meter tracks aggregate
  fatigue across repeated depletions and recoveries (Jesse, 2026-12-22):
  "A Noodle stand guy may not be able to fight off and on for hours" where
  a spec ops soldier can, and a scholar can recover Focus again and again
  but drops after the second Stamina depletion. The meter is the
  repeated-depletion rule above, counted: each depletion and recovery adds
  to it, and the conditions start when it fills. How many depletions a
  being can take, its tolerance, "comes from both and rusts with skills"
  (Jesse, 2026-12-22): attributes set a base (Endurance for Stamina, Will
  for Focus), training raises it, and rust lowers it like any skill. It
  also depends on "the beings current place in its lifespace development"
  (read as its life stage). A spec ops soldier "will likely keep up with
  both" pools; the gap is like "a scholar with a Bachelors and a physician
  with a professional degree". Life stages, Jesse (2026-12-22): "stages
  from data, but they can still be a short list of ints. The origin story
  slash tutorial follows the pc as they progress through the lifespan
  development. Fallout 3 style". So each species' data lists its own
  stages, each a few integers (when it starts and what it shifts), and a
  long-lived species can have more of them. The origin story plays the PC
  through those stages (plan, origin story). Between played stages,
  Jesse (2026-12-22): "i like choices, but the fast forward is optional.
  the pc could just get to high school and Riverdale the game." So the
  player's choices in each scene set the PC, the next stage's shifts
  apply, and nothing is auto-simulated in the skipped years. Skipping is
  the player's choice: they can stop at any stage and keep playing from
  there, such as a teen drama in high school.
- **Skill states:** unknown, theory only, practised, hidden. Transitions:
  reading or being taught raises theory; doing raises practice up to a cap
  set by theory; rust lowers practice over unused time, always on in
  every universe (Jesse, 2026-12-22, "Always on"); a universe hiding a
  skill moves it to hidden without changing its numbers.
- **Verb validity:** valid, blocked by state (asleep, restrained, in the
  wrong mode), blocked by need (no tool, no target). Each verb's check
  returns the class and the reason, so the HUD and the agent model show
  the same answer.

## 7. Boundaries

- **7 Entities:** owns the body; this system owns the words for what the
  body's numbers mean.
- **21 Agent model:** chooses verbs; this system says which verbs are
  valid. The player character goes through the same check.
- **11 Crafting and 30 Design:** recipes and designs name skills,
  proficiencies and tool qualities from this vocabulary.
- **16 Game loop:** runs a verb, charges its time, applies practice.
- **18 UI:** shows hidden skills nowhere; shows each verb's blocked reason.

## 8. How the editor controls it

The editor lists the engine's vocabulary read-only (attributes, derived
formulas, types, verbs), and edits the parts data may change (added
skills, hidden skills, skill texts and constants, proficiencies, species)
as forms. The debug console sets any character's attributes and skills.

## 9. Tests that prove it

- Every base skill id the engine's code uses exists after loading any
  universe, even one that hides it.
- A universe that adds a skill sees it in recipes and on the sheet; one
  that hides it sees it on neither, and a save made before hiding keeps the
  level.
- Derived values: table tests for each formula at each attribute band,
  and monotonic checks (more Strength never lowers carry weight).
- Verb checks: for each verb, a valid case and each blocked class, run for
  the player character and an NPC with the same sheet, giving the same
  answer.
- Loading data that tries to add a core attribute or a verb fails with a
  clear error naming the file and line.

## 10. Proposal

1. Jesse's eight core attributes (2026-12-22): IQ, Will, Affinity,
   Strength, Endurance, Dexterity, Beauty, Speed. Affinity and Beauty give
   the social mode and the dramas two attributes of their own (presence
   and looks); Speed is core rather than derived, so moves per turn come
   from it, the body's state and load.
2. Each attribute has a potential (in the genome) and a current score, as
   CDDA's max and current and Jesse's genome note describe.
3. Skills keep CDDA's theory and practice split, because Jesse's Mind
   separates knowledge from ability.
4. Proficiencies are data, as in CDDA, and are the "proficiencies" of
   Jesse's Mind note.
5. Each skill's definition carries `usable_when`: the states and tool
   qualities it needs. For system skills it is fixed in the engine
   (Jesse's invariant, 2026-12-22).
   Skills come in two kinds: system skills, which every universe has and
   may only hide, and universe skills, which a universe adds and controls.
   Each core system exposes a small set of invariant resolution functions
   (for example one ranged attack function) that every action of that
   system calls with its parameters.
6. Verbs are an engine enum with one precondition function each. Key
   bindings and menus are data.
7. Creature types and subtypes are an engine tree; species are data.
8. Jesse's derived attributes (2026-12-22): Focus from Will, the mind's
   stamina; Perception with its modifier from IQ and its current value
   falling as Focus falls; Stamina (assumed from Endurance). Sight and
   hearing ranges come from current Perception and the body's senses.
   Dexterity is hand-eye coordination; final attack values add current
   Focus and status effects.
9. Every attribute, pool, derived value and modifier is an integer
   (Jesse, 2026-12-22); see the integer rule in
   [README.md](README.md).

## 11. Open questions

1. Accepted with group 2 (2026-12-22): stamina comes from Endurance,
   unless his notebook says otherwise. The draft band names and "theory
   doesn't rust" were accepted with it.
2. Settled 2026-12-22: 0 is wasted effort without consequences and the
   bands continue in threes; magic is a core system, built later (only the
   draft band names above are left for Jesse to change).
3. Settled 2026-12-22, his words "Always on": skills rust in every
   universe, slowly losing practice when unused. That theory itself does
   not rust is my assumption, not yet his; the rate is for the skills
   spec.
4. Settled 2026-12-22, his words "Eight types. Subtypes are granular,
   like Humanoid : Human.": humanoid, beast, avian, aquatic, arthropod,
   plant and fungus, construct and other, each with fine-grained
   subtypes.
5. Settled 2026-12-22 (Jesse picked the first option): mana is the pool
   for magic and energy the pool for cybernetics, both engine pools like
   stamina, each switched on per universe and shown only where used. The
   colony game shows energy and hides mana until magic comes. The name is
   his ("Energy", 2026-12-22), as on his HUD sketch; this pool is not the
   same thing as ER, energy resistance (10).
6. Settled: "Endurance, size, Str" (Jesse, 2026-12-22, picking the
   first option offered): hit points from Endurance and body size,
   personal damage capacity from Endurance and Strength. The formulas
   (integers) belong to the attributes spec.

## 12. End goal and extension options

Needed: the eight attributes, their bands and their derived values; the base skills the
first game's systems read; proficiencies; the verb set CDDA's kind of play
needs; the type tree.

Extension options: universes add skills, proficiencies and species; hide
what they do not use; rename and re-describe; tune learning constants.
New verbs and attributes are engine changes, reviewed like any system
change (the plan's "Engine code" extension option).

## Sources

- CDDA source, read 2026-12-22: `data/json/skills.json`, `src/skill.h`,
  `src/character.h`, `src/action.h`, `src/creature.h`, `src/mtype.h`
  (github.com/CleverRaven/Cataclysm-DDA, `master`).
- [CDDA proficiencies documentation](https://docs.cataclysmdda.org/PROFICIENCY.html).
- [CDDA recipe JSON reference](https://srgnis.github.io/cdda-wiki/cdda_wiki/Recipe_JSON_Info.html).
- GURPS, Caves of Qud, Dwarf Fortress and Fallout points: general
  knowledge, not checked against a source for this note.

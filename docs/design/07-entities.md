# 7. Entities at fine detail: objects, creatures and agents

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 7 in the plan's Sprint 1.

Everything in the world that is not terrain: the things (objects), the
living things with simple minds (creatures) and the people and minds that
matter (agents), each modelled at fine detail in the reality bubble and
summarised outside it.

## 1. Jesse's vision

> for the in game entity i was thinking three main types, objects, agents
> and creatures. We can aggregate them when casting up or down simulation
> scales. (2026-12-20)

> Agents have attributes, a Mind abstraction. [...] Creatures are like
> agents but their minds are much simpiler with hard coded behaviors.
> objects follow a crafting form [...] (2026-12-20)

A hard constraint since 2026-12-17: every entity is modelled at a fine
level of detail (body parts, materials, contents, parts that wear and
break). And 2026-12-21: creature types and subtypes are hard-coded in the
engine.

## 2. What exists

**CDDA** (about 91,700 lines for creatures, body parts, characters and
NPCs): a C++ class tree, `Creature` with `monster` and `Character` (the
avatar and NPCs) under it, items and vehicles apart. Body parts are JSON
(`bodypart.h` reads them) with hit points, armour layers and functions.
Monsters are JSON types (`mtype`) with species, size, flags and special
attacks. The class tree is one of the reasons the plan chose a rewrite:
behaviour lives in virtual functions spread across tens of thousands of
lines, and a player and an NPC share code only partly.

**GridWorld** (Jesse's prototype, `docs/research/gridworld/`): generational
entity handles; an entity knows only its place and glyph; everything else
is a component, a plain struct attached and walked by systems; creature
kinds are data records with inheritance, not C++ types. Its README flags
that handles change when an entity crosses maps, which a world history
cannot afford.

**Dwarf Fortress** (general knowledge): creatures defined by tissue layers
over body parts, so a wound is a cut through skin, fat and muscle; famous
for the stories this produces and for the CPU it costs ("FPS death" in
large forts).

**S.T.A.L.K.E.R.'s A-Life**: each character is either online (full detail,
within about 150 metres of the player) or offline (a simplified level of
detail with abstract combat and travel on a global graph); the system
switches them as the player moves. The developers admit simplified needs
and team behaviour were the cost.

## 3. Responsibilities

- **One entity store** for all three kinds, with handles for fast access
  and a **stable world id** for anything history, relationships or the
  Cast must refer to across maps, saves and levels of detail.
- **Kinds:** object, creature, agent. An agent is a creature with a full
  Mind (21); a creature has a body and a simple, hard-coded mind; an object
  has a frame and components (11).
- **Bodies:** body plans from data, placed under the engine's creature
  types and subtypes (29). Each body part has tissue layers made of
  materials and functions (manipulate, walk, see, hear, breathe), and is
  where injuries and wounds sit (a broken left arm). Body parts have no
  hit points of their own: the pools are per creature ("Per creature",
  Jesse, 2026-12-22).
- **Pointwells** (Jesse, 2026-12-22; `docs/research/pointwells-notes.md`):
  every living thing, creature or agent ("Every living thing"), has two
  pools: hit points (HP, lethal damage; from Endurance and body size) and
  personal damage capacity (PDC, how much of a beating it can take; from
  Endurance and Strength). Damage comes off PDC first;
  once PDC is gone it comes off HP. Ballistic damage and some melee hits
  (a critical, a vital strike, a called attack to the neck) go straight
  to HP. Ongoing damage, such as bleeding, even internal, comes off PDC;
  once PDC is gone a bleed drains HP as one ongoing injury until treated
  ("One injury"). Every instance of HP damage adds an Injured condition;
  they stack. A hit above the wound threshold (derived from Endurance)
  also adds a wound. Worn armour gives the creature an SDC pool and DR
  and ER per type; natural armour (hide, chitin) gives only DR and ER.
  Non-living objects have structural damage capacity (SDC) with DR and
  ER per type, and may be flagged sensitive.
- **Fine detail:** every entity, bodies included, is made of materials, so
  fire, cutting, crushing and acid have something to act on.
- **Contents:** containers, pockets and the bodies that wear and carry
  things (with system 8).
- **Levels of detail:** full (in the bubble), summary (out of the bubble,
  kept as one record), counted (folded into a group's count at a higher
  scale, system 28).

It must never: decide what an entity does (21 for agents, the creature
behaviours here are the exception), draw anything (17), or store a fact
in two places (a body part's damage lives on the body part only).

## 4. Data

```text
Entity        handle (index + generation), world id (64-bit, never reused)
              kind, position or carrier, detail level
Components    plain structs: Body, Mind (agents), SimpleMind (creatures;
              swappable for a Mind as a rare event, Jesse 2026-12-22),
              Frame (objects), Contents, Wear, Faction, CastRole, ...
BodyPlan      data: parts, each with up to four tissue layers (skin,
              flesh, bone, organs; material, thickness),
              functions, attachment, injuries and wounds on it
              (no hit points of its own: HP and PDC are per creature)
SpeciesDef    data: subtype, body plan, size, simple behaviours,
              attribute ranges, diet, senses, life stages (a short
              list of integers per stage: start age and shifts to
              attributes and depletion tolerance; Jesse, 2026-12-22)
Summary       the record kept when an entity leaves full detail: world id,
              template, key state (health, inventory digest, location)
```

RAM budget (to measure in Sprint 3): an object in the bubble well under
200 bytes plus its contents; a creature under 2 KB with its body; an agent
under 16 KB with its Mind, most of it memories and relationships (23, 24).
A summary well under 256 bytes.

## 5. Inputs and outputs

- Reads: body plans, species, frames (1); vocabulary (29).
- Gives: create, destroy, find by world id, components by type, and the
  level-of-detail switch (`detail(id, level)`), used by system 28.
- Writes: only its own store. Other systems change components through
  their own functions (damage through combat, wear through items).

## 6. Equivalence classes and transitions

- **Kind:** object, creature, agent. Transitions: a creature that dies
  becomes an object (a corpse keeps its body parts and materials); an
  agent never becomes a creature, but a dead agent's world id stays in
  history.
- **Life state** (creatures and agents): healthy, hurt (PDC reduced),
  injured (any HP damage; Injured conditions stack), incapacitated, dead
  (HP gone). Transitions from damage, treatment and time.
- **Injury and wound** (per body part): a wound (a hit above the wound
  threshold) is treated with basic skill or first aid, recovers fairly
  quickly and can become infected; an injury (any HP damage, such as a
  broken arm) carries separate injury and pain debuffs until healed or
  treated with a higher skill (paramedic, doctor) or special medicine,
  with realistic but gamified recovery times.
- **Object condition:** intact, damaged (SDC reduced), marked (a hit
  rounded down to 0 damage), broken (SDC gone, or any pass-through or
  damage past DR on a sensitive object).
- **Detail level:** full, summary, counted. Full to summary when leaving
  the bubble (state folded into the summary); summary to full when
  entering (state rebuilt from the summary and caught up, system 28);
  summary to counted when a level scales up, except for Cast members (31),
  who are never counted away.

## 7. Boundaries

- **29 Vocabulary:** attributes, skills, creature types and verbs.
- **21 Agent model:** owns the Mind; this system stores it as a component.
- **8 Items, 9 Vehicles, 11 Crafting:** objects' use, vehicles and making.
- **10 Combat:** applies damage to body parts and materials.
- **28 Scaling:** decides when detail changes; this system performs it.
- **15 Saving:** writes the store, summaries included.
- **22 to 24, 31:** refer to entities only by world id.

## 8. How the editor controls it

Body plans, species and frames are forms. The debug console spawns any
entity at any detail level, edits any component, and shows a creature's
body part by part (the inspector from GridWorld, grown up).

## 9. Tests that prove it

- **World ids last:** an entity keeps its world id across a map change, a
  save and load, and a full to summary to full round trip.
- **Round trip of detail:** full to summary to full keeps every fact the
  summary promises (health, key items, relationships by id).
- **Death keeps the body:** a creature killed by a cut has a corpse whose
  cut body part shows the cut through its layers.
- **Materials everywhere:** every loaded species and frame resolves to
  materials; a loader check names any that do not.
- **Counts add up:** counting a group of summaries and expanding it again
  gives the same number of entities of each template.

Larger entities (Jesse, 2026-12-22): "The tile grid needs to be able to
handle entities larger than a single square like tabletop games do." An
entity has a footprint in whole cells (tabletop sizes as defaults: one
cell for small and medium, 2 by 2 for large, 3 by 3 for huge, 4 by 4 or
more for gargantuan; and height in levels only for things taller than a
storey, since a cell is one storey tall and a person fits in one), a reference
cell, and a handle in every cell it covers (Cogmind's way). Squeezing
through a gap one size smaller costs extra, as in the tabletop rules.
Area effects hit a large entity once, not once per cell. Built in from
Sprint 3, because retrofitting is painful (Cogmind's lesson). Cybernetics
are in the first slice (2026-12-22) as body parts and implants.

## 10. Proposal

1. One entity store with components, as in GridWorld, plus a 64-bit world
   id that is never reused.
2. Three kinds: objects, creatures, agents. Creatures run hard-coded
   behaviours chosen by their species; agents run the Mind.
3. Bodies as body parts with tissue layers of materials, as Dwarf
   Fortress does, kept within the RAM budget by summarising outside the
   bubble.
4. Three detail levels, with Cast members never counted away.

## 11. Open questions

1. Settled 2026-12-22, his words "Yes to rare event. In code it should be
   as aimple as swapping out one mind type for another.": a creature can
   be raised to an agent (an uplifted animal, a pet that becomes a
   character, a native creature given cybernetics) only through an effect
   (a trigger, a drama, a design). The entity keeps its body and id; its
   SimpleMind component is swapped for a Mind (section 4).
2. Settled 2026-12-22, his word "Four": every body part has up to four
   tissue layers, skin, flesh, bone and organs. Organs give internal
   bleeding and cybernetic organs a place inside the body.
3. Settled: "Per creature" (Jesse, 2026-12-22). One pair of HP and PDC
   pools per creature; body parts carry injuries and wounds but have no
   hit points of their own.

## 12. End goal and extension options

Needed: the store, world ids, the three kinds, bodies with layers, the
detail switch, summaries.

Extension options: universes add species and body plans; new components
for new systems; robots and ships as objects with frames (9, 20).

## Sources

- CDDA source, read 2026-12-22: `src/creature.h`, `src/character.h`,
  `src/mtype.h`, `src/bodypart.h`.
- GridWorld README in this repo (`docs/research/gridworld/README.md`).
- [Inside the AI of S.T.A.L.K.E.R. (Game Developer interview)](https://www.gamedeveloper.com/game-platforms/interview-inside-the-ai-of-i-s-t-a-l-k-e-r-i-).
- Dwarf Fortress tissue layers: general knowledge.

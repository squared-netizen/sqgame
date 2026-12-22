# 30. The design skill

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 30 in the plan's Sprint 1.

Players and agents design new items inside the game, within trade-offs
taken from real engineering, instead of modding the game. A design is
content in the same format a universe author writes, so this system is, in
Jesse's words, "a pseudo game slash mod writer".

## 1. Jesse's vision

> CDDA required a user to mod the game inorder to add something. i want a
> design and engineering skill. Where if you want to add autofire to this
> coil gun you made you can use a drafting kit or table or studio or CAD.
> (2026-12-20)

> The design skill, is a skill. in what state the skill can be used will
> be defined in the skills definition. This one is an invariant. Thess are
> things we need to work out. Thr design skill will be a useful subsystem,
> like a pseudo game slash mod writer. We would use some relatively simple
> proportions and inverse variation function to determine whats possible.
> As a simple example, not a final design choice, firearms can trade
> recoil for power, rate of fire for heat, or something. For research we
> will look into real engineering tradeoff and game them. (2026-12-21)

His drama example also leans on it: "Now the game has a design mechanic
it can have a research mechanics" (2026-12-20).

## 2. What exists

**CDDA** has no in-game design. New items are JSON, written by modders.
Its recipes and vehicle parts are the nearest thing: a vehicle's speed
comes from engine power against mass, which players tune by building.

**BattleTech construction.** A mech is a fixed tonnage budget shared by
engine, armour, heat sinks, weapons and ammunition, with a second budget
of critical slots. Raising one lowers another; heat sinks cap how much
firepower can be sustained; an XL engine buys speed or weapons at the cost
of survivability. Players' design guides centre on matching speed to role,
maxing armour, and carrying enough heat sinks to fire one range bracket at
once. It is the clearest tabletop proof that a few shared budgets make
design interesting without a physics engine.

**From the Depths' advanced cannon.** Gauge, barrel length, autoloader
size (which caps shell length), cooling units and recoil absorbers trade
against each other: bigger gauges penetrate more but give less damage per
volume; small gauges gain more from each cooling unit; recoil absorbers
scale linearly with size; gunpowder shells need a minimum barrel length to
burn fully. Players lean on a community optimiser spreadsheet for the
numbers, which is a warning: when the relations are too many and too
hidden, players stop designing and start looking up answers.

**Real engineering: Ashby's material indices.** Engineers choose materials
by a performance index derived from the function, the objective and the
constraint, with free variables eliminated: a light, stiff tie is best by
E/ρ (stiffness over density), a light, stiff plate by E^(1/3)/ρ, and a
light, stiff beam by E^(1/2)/ρ (the last is the standard Ashby index; the
page read for this note confirmed the first two). Objectives conflict:
ceramics may top a stiffness index while their cost rules them out, so a
composite wins on balance. This is exactly "simple proportions and inverse
variation": each index is a power-law ratio, and the conflicts are the
game.

**Real engineering: a firearm.** The physics gives Jesse's example clean
relations (standard mechanics, simplified by ignoring propellant gas):

| Quantity | Relation | Kind |
| --- | --- | --- |
| Power (muzzle energy) | E = ½·m·v² | product |
| Projectile momentum | p = m·v | product |
| Free recoil velocity of the gun | V = p / M | inverse variation in gun mass M |
| Free recoil energy | E_r = p² / 2M = (m / M)·E | proportional to power, inverse in gun mass |
| Heat per shot | Q = k·E | proportional to power |
| Sustained rate of fire | R_max = C / Q | inverse variation in heat per shot (C = cooling) |
| Coil gun charge time | t = E_cap / P_supply | inverse variation in supply power |

So "recoil for power" is E_r ∝ E·m/M, and "rate of fire for heat" is
R_max ∝ C/E. A designer who wants more power pays in recoil unless they add
mass, and pays in sustained fire unless they add cooling, which adds mass
and volume.

## 3. Responsibilities

- **Frame families:** the kinds of thing that can be designed (a firearm,
  a coil gun, a blade, a plate of armour, a vehicle chassis, an engine, a
  structure). Each family declares its parameters, their ranges, its
  derived stats, its features and the relations between them.
- **Relations:** a small fixed set of forms the engine evaluates:
  proportional (y = k·x), inverse (y = k/x), product (y = k·x1·x2) and
  power (y = k·x^n). Nothing else, so every relation can be shown to the
  player as a sentence ("double the power, double the recoil").
- **Integer arithmetic** (Jesse, 2026-12-22): every parameter and stat is
  an integer in a stated unit (grams, millimetres, joules, per-mille), and
  each relation is evaluated in 64-bit integers with one rounding rule, so
  the same design gives the same stats on every device. A power relation
  uses a small table of whole and half powers rather than floating point.
- **Budgets:** mass, volume, cost and complexity, shared by every
  parameter and feature in a design.
- **The skill's effect:** how close a design can come to the ideal
  frontier, how many features and parameters a designer can handle, and
  how many hidden flaws a design carries.
- **Designs:** the records the system produces, valid content in the same
  data format as a universe's own items and recipes.
- **Usable states:** when and where designing is allowed, from the design
  skill's definition (system 29), an invariant.
- **A shared system** (Jesse, 2026-12-22): the design system is the same
  in every sqgame universe, and its resolution functions (evaluating a
  design against its family's relations and the designer's skill) are
  invariant. Universes supply frame families as data; they never replace
  the evaluation.

It must never: make an item whose stats come from anywhere but its
family's relations; beat the frontier; or write a design straight into the
world. A design becomes an item only through crafting (11).

## 4. Data

```text
FrameFamily (data record, universe)
  id, name, base components (from crafting's component kinds)
  parameters: [ {id, unit, min, max, default} ]
  stats: [ {id, unit, relation: kind + inputs + constant k} ]
  budgets: mass, volume, cost, complexity (each a stat)
  features: [ {id, needs: skill level, components, adds parameters and
               relations} ]          e.g. autofire, a suppressor, a scope

Design (data record, made in play or by an author)
  id, family, designer (entity id), parameter values, features
  computed stats, efficiency (from skill), flaws (some seen at design by
  skill, the rest hidden until tested)
  derived recipe: the parts and components crafting must make

DesignTool qualities (crafting's tool qualities)
  DRAFTING 1 drafting kit, 2 drafting table, 3 studio, 4 CAD
```

A design is a few hundred bytes. Designs live in the save's content table
beside the universe's records, and in the designer's knowledge (21).

## 5. Inputs and outputs

- Reads: frame families, components and materials (1, 11); the designer's
  skill, proficiencies and attributes (29); tool qualities in reach (8).
- Gives: `evaluate(family, parameters, features, designer) -> stats or
  reasons`; `commit(design) -> design id`; `recipe(design)`.
- Writes: the design into the save's content table and the designer's
  knowledge; a history event (22) when a design is first proven.

## 6. Equivalence classes and transitions

States of a design:

1. **Sketch:** parameters set, not yet checked.
2. **Valid:** inside every range and budget; stats computed; the
   designer's skill reveals some flaws (Jesse, 2026-12-22, "Skill shows
   some").
3. **Prototype:** one item crafted from it.
4. **Proven:** tested in use; its flaws are now known and listed.
5. **Shared:** taught to another agent, written down as a blueprint item
   that can be found, stolen, bought or copied (Jesse, 2026-12-22), or
   exported as content (1, 31).

Transitions: evaluate (1 to 2 or back with reasons), craft (2 to 3, by
system 11), test (3 to 4: firing, wearing, driving it reveals flaws),
revise (any to 1, producing a new design id that records its parent),
teach or export (2 to 4 into 5).

Classes of a designer, by skill level: novice (few parameters, low
efficiency, many flaws), journeyman, expert, master (all parameters and
features of a family, near the frontier, rare flaws).

## 7. Boundaries

- **29 Vocabulary:** owns the design skill and its usable states.
- **11 Crafting:** makes items from a design's derived recipe; owns
  materials, parts and components and their real manufacturing steps.
- **8 Items:** an item made from a design points at the design for its
  stats.
- **10 Combat:** reads a weapon's stats; never knows whether a universe
  author or a player made it.
- **21 Agent model:** NPC designers (the lead researcher in Jesse's drama)
  use the same evaluate and commit.
- **31 Cast and dramas:** a drama may commission a design; it reaches the
  world only through the turn-boundary handover.
- **1 Cartridges:** a player's design can be exported as content.

## 8. How the editor controls it

Frame families are edited as forms, with each relation shown as a
sentence and a small chart of the trade-off. The editor's design screen is
the same screen a player uses at a drafting table, with the skill effect
switched off, so authors make universe items with the tool players use.

## 9. Tests that prove it

- **Monotonic relations:** for each family, raising a parameter moves each
  stat only in the direction its relation says (more gun mass never raises
  felt recoil).
- **The frontier holds:** a property test samples parameters and checks no
  design at any skill level beats the ideal (efficiency 1.0) design.
- **Budgets hold:** no valid design exceeds a budget; one unit over is
  rejected with the reason.
- **Round trip:** design, then recipe, then craft, then the item's stats
  equal the design's computed stats within the builder's variance.
- **Usable states:** designing is refused in each state the skill's
  definition excludes (asleep, in combat, without a DRAFTING tool of the
  needed level), for the player and an NPC alike.
- **Save and export:** a design survives save and load, and export and
  import into another universe that has the same family.

## 10. Proposal

1. Designing works on frame families declared in the universe's data, with
   relations limited to proportional, inverse, product and power forms,
   and four shared budgets.
2. The design skill sets efficiency (how close to the frontier), the
   number of parameters and features, and the chance of hidden flaws.
3. Tool qualities DRAFTING 1 to 4 (drafting kit, table, studio, CAD) set
   the complexity a designer can handle there and how long it takes.
4. A design is ordinary content with a derived recipe; crafting builds it;
   testing reveals its flaws.
5. Research is part of this system (Jesse, 2026-12-22, "Part of
   design"): research acts unlock families, features and better values,
   and NPC researchers in dramas use the same rules. Fields such as
   medicine and biology are specializations of the design skill ("A
   specialization"), so implants and drugs use the same rule as
   engineering; cybernetics in the first slice is the first test.
6. Each family's relations come from a short research note on the real
   engineering (firearms, coil guns, armour, structures, engines), written
   when that family is first needed, as Jesse asked.
7. The first game ships the families Jesse listed (weapons, armour,
   clothing, computers, vehicles, drugs and medicine), each as a simple
   first version under "Wide and shallow" (open question 4; that each is
   shallow is our reading).

## 11. Open questions

1. Settled 2026-12-22, his words "Part of design": in-game research is
   part of this system; research unlocks families, features and better
   values. Medical and biological research (the lead researcher's work on
   the native people in his drama) is a specialization of this skill
   (his words "A specialization"), like Design : Medical, so one research
   rule serves ships, implants and drugs.
2. Settled 2026-12-22. Asked when a player learns a design's flaws (only
   by testing, at once, or skill shows some), Jesse picked "Skill shows
   some" (the option's label): a skilled designer spots some flaws while
   designing, and testing a prototype reveals the rest.
3. Settled 2026-12-22. Asked whether the player can get hold of NPC
   designs (blueprints as items, taught only, or products only), Jesse
   picked "Blueprints as items" (the option's label): an agent knows a
   design, and it can also be written down as an item, like a data chip,
   that the player can find, steal, buy or copy.
4. Asked 2026-12-22 which families the first game has (firearm and
   armour plate, coil gun and armour plate, or all three), Jesse answered:
   "weapons, armor, clothing, computers, vehicles, drugs, medicine, etc."
   and asked first to "workout the entire tree; material, parts,
   components, frames and formfactors". That research is in
   `docs/research/crafting-tree.md`, and its four questions are settled
   (one item record with roles, formulas for drugs and medicine,
   disassembly plus salvage). So the first game's families are the ones
   he listed (weapons, armour, clothing, computers, vehicles, drugs and
   medicine), each as a simple first version under "Wide and shallow"
   (the plan). That last step is our reading of his two answers.

## 12. End goal and extension options

Needed: frame families with the four relation forms and budgets; the skill
effect; the design screen; designs as content; DRAFTING tool qualities;
two families in the first game.

Extension options: universes add families and features; research, part
of this system (Jesse, 2026-12-22), unlocks them and better values; designs exported as add-on cartridges; vehicle and
ship design (systems 9 and 20) as large families.

## Sources

- [Battlemech design strategies](https://pages.cs.wisc.edu/~lacasse/mech_design.html) (BattleTech construction trade-offs).
- [From the Depths wiki: advanced cannon](https://fromthedepths.wiki.gg/wiki/APS).
- [Material selection (Wikipedia)](https://en.wikipedia.org/wiki/Material_selection) (Ashby charts and indices).
- Firearm relations: standard mechanics (momentum and kinetic energy),
  simplified; propellant gas adds to recoil and is left out.

# Jesse's Cast, skills, design skill and sharing notes (2026-12-21)

> Jesse's message in the sqgame channel on 2026-12-21, kept here word for
> word. It starts Sprint 1 ("we can start the system design and research
> can begin in the background") and settles several points left open by
> his notes of 2026-12-20
> ([entity-cast-scale-notes.md](entity-cast-scale-notes.md)). Unlike
> those notes, these are decisions, except where he says otherwise (the
> firearm trade-offs are "a simple example, not a final design choice").

## The notes

```text
we can start the system design and research can begin in the background. a lot needs designed and a few specifications will be needed. 

The Cast includes the player. but they matter becuase they are the protagonist. They do not get automatically "simulated". Game play IS the simulation. As thenpc drags the reality bubble around , mixed with the dramas, and the macro simulation creates the story, the setting and the narrative.

All skills, core attributes, derived attributes, creature types, subtypes, etc. will be hard coded into the game engine. as well as the action verbs; much like CDDA and similar roguelikes. Some things like skills can be added, hidden or changed, things like core attributes will be stable. 


The design skill, is a skill. in what state the skill can be used will be defined in the skills definition. This one is an invariant. Thess are things we need to work out. Thr design skill will be a useful subsystem, like a pseudo game slash mod writer. We would use some relatively simple proportions and inverse variation function to determine whats possible. As a simple example, not a final design choice, firearms can trade recoil for power, rate of fire for heat, or something. For research we will look into real engineering tradeoff and game them. For crafting subsystem we will look into real manufacturing requirements and abstract them or game them like CDDA.


As for players sharing content thats part of the systems design. players can share as little as a single character entery from their character bible to an entire ecosystem and beastiary, to an entire universe.
```

## What the notes decide

1. **Sprint 1 has started** (2026-12-21). The system reviews and their
   research run in the background; some systems will need written
   specifications (the list is in [../design/README.md](../design/README.md)).
2. **The player character is in the Cast, as its protagonist.** The PC
   is never simulated automatically, in a drama or anywhere else: play
   is the PC's simulation. The story, the setting and the narrative come
   from three things together: the PC moving the reality bubble, the
   dramas running in the background, and the macro simulation (the
   faction, empire and universe scales).
3. **The engine hard-codes its core vocabulary, as CDDA and similar
   roguelikes do:** skills, core attributes, derived attributes,
   creature types and subtypes, and the action verbs. Some of it can be
   changed by data: skills can be added, hidden or changed. Core
   attributes stay stable.
4. **The design skill is a skill.** When and where it can be used (its
   usable states) is set in its skill definition, and that rule is an
   invariant. It works as a subsystem of its own, a kind of game and mod
   writer inside the game: simple proportions and inverse-variation
   functions decide which designs are possible. His example, which is
   not a final choice: a firearm can trade recoil for power, or rate of
   fire for heat.
5. **Research real engineering and manufacturing, then game it.** The
   design skill's trade-offs come from real engineering trade-offs,
   abstracted into game rules. The crafting system's requirements come
   from real manufacturing, abstracted or gamed the way CDDA does.
6. **Sharing is part of the systems design.** Players can share any size
   of content: one entry from their character bible, an ecosystem and
   its bestiary, or a whole universe.

## How this reads against the plan

- **"Rules are data" is narrowed, not dropped.** The confirmed vision
  says the engine "does not hard-code one game; the rules and content
  come from data". After these notes, the engine fixes the vocabulary
  every game uses (attributes, the base skills, creature types, verbs),
  and universes, campaigns and add-ons supply the content and change
  what the engine allows to change (skills). This matches CDDA, where
  the four core stats and the action set live in C++ while skills,
  species and most content live in JSON.
- **One agent model still holds.** The PC uses the same agent model and
  action checks as every NPC (his agent notes); what differs is that no
  scheduler ever runs the PC's mind. The PC's choices come from the
  player.
- **Dramas never move the PC.** A drama may touch the world the PC lives
  in (a hidden wing appears, an order of construction mechs arrives, in
  his Dec 20 example), handing results over at a turn boundary, but it
  never acts for the PC.
- **Character bible** is a new term: a player's own collection of
  characters, kept outside any one save, from which a single character
  can be shared. Its shape is a question for review entry 1 and the
  Cast note.

## Where the notes touch the plan

For the Sprint 1 review (`docs/plans/sqgame.md`, the table in Sprint 1):

- **The PC in the Cast, dramas, the macro simulation:** entry 31 (the
  Cast and dramas, new), with 21 (the agent model), 28 (scaling and
  reducing) and 6 (turns and the scheduler).
- **Hard-coded skills, attributes, creature types and verbs:** entry 29
  (new), with 7 (entities) and 16 (the game loop and actions).
- **The design skill and engineering trade-offs:** entry 30 (new), with
  11 (crafting) and 29.
- **Real manufacturing requirements in crafting:** entry 11.
- **Sharing from one character to a universe:** entry 1 (data loading
  and cartridges) and entry 31 (the character bible).

## Later: what "this one is an invariant" means (2026-12-22)

His answer, word for word, to what the design skill's invariant protects
(the options were its usable states, the skill itself, or both):

```text
Its useable states, but more than that. at a higher level of abstraction the idea that all sqgame universes have the same crafting system, combat system, design system, vehicle piloting system, etc. Skills directly related to these systems are invariant. They always exsist. even if the universe hides them, becuase maybe a slice of life style narrtive doesnt need a combat system and a hack n slash shootem up doesnt need communication  skills. 

At some point a system needs an ingame or metagame connection to the game itself. A combat system needs combat skills, it needs function that read that calculates the effectiveness of an attack or defense. Its these function that i want to be invarients. For example, if all ranged attacks work the same way, even if they require different skills and circumstances, then the attack action need only call the attack function and feed it the relavent parameters. 


At any point if i use ambiguous language or contradict myself say so.
```

### What it decides

- **Every sqgame universe has the same core systems:** crafting, combat,
  design, vehicle piloting, and others of the same kind (his mention of
  communication skills implies a communication or social system among
  them).
- **Skills tied to those systems are invariant:** they always exist, even
  when a universe hides them (a slice-of-life story may hide combat; a
  hack and slash game may hide communication).
- **The invariants are the resolution functions:** the functions that
  connect a system to play, such as the one that works out how effective
  an attack or a defence is. Every ranged attack calls the same ranged
  attack function with its own parameters (skills, weapon, circumstances).
- **The design skill's usable states** are part of this, as he first said.
- **His standing ask:** flag ambiguous language or contradictions when
  they appear.

### Settled: core skills can only be hidden

Asked whether a universe can still change a core skill (renaming
Marksmanship or retuning how it grows) or only hide it, given his notes of
2026-12-21 said skills "can be added, hidden or changed", he answered on
2026-12-22, word for word:

```text
core skills can only be hidden, unless they wish to recompile the engine. Though they can add skills. For example, say a user wants a Neo Noir Blade Runner detective game and a generic deduction skill isnt enough, they can add    other law enforcement and crimimal skills to the game. They would mostly add a qualitative scale to the success.
```

So: core skills (those tied to the shared systems) can only be hidden by
a universe; changing one is an engine change, made by recompiling.
Universes can add skills of their own (his example: law enforcement and
criminal skills for a neo-noir detective game, where a generic deduction
skill is not enough), and an added skill mostly adds a qualitative scale
to success. How an added skill reaches the fixed resolution functions is
the next question to him.

## Later: how added skills plug in, and outcome scales (2026-12-22)

Asked whether an added skill such as Interrogation plugs in only through a
generic skill check with a qualitative result, also as the skill a core
system's function names, or both, he answered, word for word:

```text
lets do both. I was thinking skills and qualitative outcomes hace numeric ranges. Maybe negative values for failure and positive values for success. They could be done in threes: 1-3 partial (-1)-(-3) botched. 


Also note that some skills when failed lie to the player. The player gets a result, not a score. maybe as a qualitative outcome, but an interrogation skill doesnt tell them when they failed. 

Another good example of the usefulness of skill hiding is genre. A high fantasy magic universe doesnt need Engineering : Nuclear specialization. It needs Spellcraft : Invocation specialization. Having the former appear in a pure fantasy game would be disorderly and cluttered.
```

### What it decides

- **Both:** an added skill can be used through a generic skill check, and
  can be named as the skill a core system's resolution function uses.
- **Outcomes are signed integers with words:** positive for success,
  negative for failure, in bands of three: 1 to 3 is partial success, -1
  to -3 is botched.
- **Some skills hide failure:** the player gets a result, not a score,
  and a failed interrogation does not say it failed.
- **Skills have specializations** (Engineering: Nuclear, Spellcraft:
  Invocation), and hiding by genre keeps a fantasy universe free of
  nuclear engineering.

### Settled the same day: 0, the bands beyond, and magic

Asked what 0 means, which bands sit beyond 3 and -3, and whether magic is a
core system or an added skill, he answered, word for word:

```text
yes. the bands continue. 0 means nothing happended, wasted effort, not failure not success. Think failure but without consequences.

Magic is a core system. but it comes later. I want to focus on one genre at a time. and i choose Space SiFi, with a colonial plot.
```

So: the bands continue in threes beyond 3 and -3; 0 means nothing
happened, wasted effort, neither failure nor success ("failure but without
consequences"). Magic is a core system, built later. sqgame focuses on one
genre at a time, starting with space science fiction with a colonial plot.
Names for the bands beyond partial and botched are not given; note 29
proposes draft names.

## Later: dramas, elites and the player character (2026-12-22)

Asked whether a drama can aim at the player character (a target but never
an actor, never a target, or a target only after contact), with his Dec 20
"never need to interact" and "he must be eliminated" flagged as
ambiguous, he answered, word for word:

```text
target, not actor, but they also change the world. Dramas only take place among elites and never more than 1 relationship nodes deep. With the first node always being the elites immediate family (whatever that means to that agent) friends, coworkers. Elites almost always have a relationship to eachother. even if they doesnt know eachother. for example, the Commander of Colonial security has a relationship with the leader of the Native Libration Front, even though they have never met. they are opponents. An recognized opponent to an elite is an elite.
```

### What it decides

- **The player character can be a drama's target, never its actor.** A
  drama can aim at the PC (a job offer, a threat, a hit) but never decides
  what the PC does.
- **Dramas also change the world,** not only the people in them.
- **Dramas take place only among elites.**
- **A drama's graph is never more than one relationship node deep.** The
  first node is always the elite's immediate family (whatever family means
  to that agent), friends and coworkers.
- **Elites almost always have a relationship to each other,** even when
  they have never met: the Commander of Colonial Security and the leader
  of the Native Liberation Front are opponents.
- **A recognized opponent of an elite is an elite.**

### Settled: who is in the Cast

Asked whether "elite" and "Cast member" are the same set, he answered,
word for word:

```text
yes elites are the cost. but the cast also includes the pc and everyone the pc interacts with on a regular basis. In some games the cast is quite large and sqgame will be no different.
```

"cost" is read as "cast". So every elite is in the Cast, but the Cast is
wider: it also holds the player character and everyone the PC interacts
with on a regular basis. The Cast can be large. Dramas still run only
among elites, so a Cast member who is not an elite is not a drama's
centre (they may still be in an elite's first node).

### Settled: dramas and a PC outside the elites' reach

Asked whether a drama can still target a PC who is neither an elite nor
within one relationship of one, he answered, word for word:

```text
Thats the thing, if the pc chooses to play "slice of life" they get a job, work there, interact with npcs, start a relationship and a family Fable style then likely no. the pc doesnt deal directly with the drama, unless if spirals. A civil war or economic collapse will effect the npc no matter what they are doing. 

However, the point will be to invlove the pc, at least in the sqgames i will author.
```

"effect the npc" is read as "affect the PC". So:

- **A PC outside the elites' reach is not targeted directly.** A PC living
  a slice of life (a job, the people there, a relationship, a family, as
  in Fable) likely never deals with a drama directly.
- **Dramas reach everyone when they spiral:** a civil war or an economic
  collapse changes the world for the PC whatever they are doing. This is
  the "dramas also change the world" half of his earlier answer.
- **Authored games aim to involve the PC.** In the sqgames Jesse authors,
  the point is to bring the PC in, so a campaign needs ways to draw the
  PC into an elite's first node (a job with an elite, a family tie, a
  recognized opposition).

## Later: in-game research is part of design (2026-12-22)

Asked whether in-game research (the lead researcher's off-the-books
research in his Dec 20 drama) is its own core system after the first
game, part of the design skill, or its own core system in the first
slice, with his Dec 21 "For research we will look into real engineering
tradeoff" read as the project's own design research rather than a game
mechanic, he answered, word for word:

```text
Part of design
```

So in-game research belongs to the design skill: research unlocks design
families, features and better values. He did not object to reading his
Dec 21 line as the project's own research.

Asked the same day whether design also covers medicine and biology as a
specialization (like Design : Medical), or whether that research is
something else, he answered, word for word:

```text
A specialization
```

So medical and biological research is a specialization of the design
skill, and one research rule serves ships, implants and drugs alike.

## Later: content is JSON only (2026-12-22)

His question of 2026-12-17, "Could be lua or json, or some combination?",
was put back to him with three options (JSON only, JSON plus Lua for
records that need logic, Lua tables for everything), noting that his
later answers put the rules in fixed engine functions with universes only
supplying values. He answered, word for word:

```text
JSON only
```

So every record in a cartridge is JSON data; all logic lives in the
engine's resolution functions. Lua stays out of records; a few small
engine hooks remain a later, separate decision if a real use appears.

## Later: personality traits are a short fixed list (2026-12-22)

Asked whether traits are a short list fixed in the engine and handled like
skills (universes can hide them or add their own), the full set from his
agent notes fixed from the start, or universe data, with the ambiguity
flagged (his Dec 21 list of hard-coded things ends in "etc.", while note 21
treated trait dimensions as universe data), he answered, word for word:

```text
Short fixed list
```

So the engine fixes a short list of trait dimensions (from his notes:
altruism to sadism, introvert to extrovert, honesty, bravery, curiosity
and a few values). Like core skills, a universe can hide them and add
its own; the fuller set in his agent notes (Dark Tetrad, Light Triad,
value orientations) can come later as engine traits or universe traits.

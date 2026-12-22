# 21. The agent model and the Mind

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 21 in the plan's Sprint 1.

One model for every agent, the player character included: what an agent
is made of (its Mind: genome, personality, knowledge), how much thinking
it gets each turn, how it chooses, and the one action interface every
choice, the player's too, goes through.

## 1. Jesse's vision

> Agents have attributes, a Mind abstraction. They are made of three main
> things a genome, this is a string containing all the creatures attribute
> potentials and current scores; a personality, their history,
> relationship graph and things like altuism vs sadism score, introvert
> extrovert, fears, likes, addictions, etc; and knowledge, skills,
> abilities, proficiencies. (2026-12-20)

> The Cast includes the player. but they matter becuase they are the
> protagonist. They do not get automatically "simulated". Game play IS the
> simulation. (2026-12-21)

His agent notes of 2026-10-17 (`docs/research/agent-architecture-notes.md`)
propose the controller: one agent model for player and NPCs; traits and
values as biases; fast, slow and reflective processing with budgets; an
HFSM that picks a domain, decision trees and programs that score choices
inside it, and an action interface that checks and commits. He set replay
aside on 2026-12-20: each system is proven by its own tests.

## 2. What exists

**CDDA:** NPC AI (`npcmove.cpp` and friends) and monster AI (`monmove.cpp`)
are separate C++ code, hand-written per situation; the player is a
`Character` like an NPC but its actions come from `handle_action.cpp`, a
different path. NPCs have a small personality (aggression, bravery,
collector, altruism) and opinions of the player (trust, fear, value,
anger). Players' long-standing complaint is that NPCs feel thin and
behave oddly in fights (general knowledge, forum threads).

**Dwarf Fortress** (general knowledge): personality facets (about fifty)
and values (about thirty) shape needs, thoughts and stress; players
retell the stories this produces; the cost shows up as slowdown.

**S.T.A.L.K.E.R.'s A-Life:** offline characters run a simplified level of
detail; "smart terrains" hand out tasks such as sleeping, which the lead
developer admits is not true need-driven behaviour. Honest proof that a
level of detail for minds is needed and that its seams show.

**The Sims** (general knowledge): needs and advertised actions (objects
advertise what they satisfy); cheap and readable; the reason players can
predict a Sim.

**Utility AI and HFSMs** are the common game industry tools for exactly
the split Jesse's notes draw: a state machine picks the context, utility
scores pick the act.

## 3. Responsibilities

- **The Mind,** a component of every agent (7), in three parts:
  - **Genome:** potentials for attributes and traits, inherited and
    compact; with the current scores beside it, it is the "string" Jesse
    describes and the core of a character-bible entry (31).
  - **Personality:** trait dimensions, a short list fixed in the engine
    (Jesse, 2026-12-22, "Short fixed list": altruism to sadism, introvert
    to extrovert, honesty, bravery, curiosity and a few values; the notes'
    Dark Tetrad, Light Triad and value orientations can follow), fears,
    likes and addictions; history and relationships
    are kept by systems 22 to 24 and referred to by id.
  - **Knowledge:** skills, abilities and proficiencies (29), plus what the
    agent believes and remembers (23).
- **Capacity tiers:** how much Mind an agent carries and how much thinking
  it gets: background agent, named agent, Cast member, and the player
  character, who carries a full Mind but is never run by the controller.
- **The controller** for every agent but the player character: the domain
  state machine, candidate acts, scoring by personality, state and goals,
  and per-turn budgets.
- **The action interface:** the one place where any agent's chosen act,
  the player's included, is checked against the verb rules (29) and
  committed to the game loop (16).

It must never: let an NPC do what the action interface would refuse the
player, or the reverse; run the player character's choices (the player
makes them); or read the world's truth where it should read the agent's
beliefs.

## 4. Data

```text
Mind
  genome      fixed layout: attribute potentials, trait potentials,
              heritable markers (a few dozen bytes)
  sheet       current attribute scores, skills, proficiencies (29)
  traits      current trait values (start from the genome, move slowly)
  state       needs and emotions (hunger, fatigue, fear, anger, ...);
              Focus and Stamina pools (29), integers
  goals       a short ranked list
  tier        background | named | cast | player
  refs        memory store id (23), relationship node id (24)
Controller (not saved, rebuilt each load)
  domain      survival, work, trade, social, combat, rest, travel
  budget      this turn's thinking allowance by tier
```

RAM by tier, to measure in Sprint 3: background under 1 KB, named under
8 KB, Cast and the player under 32 KB including memories and ties.

## 5. Inputs and outputs

- Reads: the agent's senses (14), its beliefs and memories (23), its
  relationships (24), its body (7), and the verb rules (29).
- Gives: `decide(agent) -> act` for controller-run agents; `submit(agent,
  act)` for every agent, used by the HUD for the player character.
- Writes: chosen acts to the game loop's queue (16); new goals and state
  changes to the Mind; decision traces (19).

## 6. Equivalence classes and transitions

- **Tier:** background, named, Cast, player. Transitions: a background
  agent who matters to the story is promoted to named or Cast (31); a
  named agent no one has met for long enough may fall back to background
  (never a Cast member); the player character's tier never changes while
  they are the player.
- **Domain:** survival, work, trade, social, combat, rest, travel.
  Transitions on events: a threat seen moves anyone to combat or survival;
  the threat gone returns them to their schedule.
- **Thinking mode:** fast (habit and reflex), slow (planning), reflection
  (after a big event). The budget sets how far up an agent may go each
  turn.

## 7. Boundaries

- **29 Vocabulary:** attributes, skills and verbs; the action interface
  calls its verb checks.
- **7 Entities:** stores the Mind as a component; owns the body.
- **22 History, 23 Memories, 24 Relationships:** the Mind refers to them;
  it never copies them.
- **25 VM:** if used, it scores or parameterises candidates inside a
  domain; it never commits an act.
- **26 Dialogue:** dialogue acts are acts like any other, chosen here.
- **31 Cast and dramas:** in a drama the controller runs at the drama's
  coarse time step; dramas never run the player character.
- **16 Game loop:** receives committed acts and charges their time.

## 8. How the editor controls it

The core trait dimensions are fixed in the engine, as core skills are; a
universe can hide them and add its own trait dimensions (Jesse,
2026-12-22). Added traits, value orientations, needs and agent templates
are universe data, edited as forms. The debug console's agent inspector shows
an agent's Mind, its current domain, its last decision and why (19), and
can set any value or switch an NPC to manual control.

## 9. Tests that prove it

- **One interface:** for each verb, the same act from the player character
  and from an NPC with the same sheet is accepted or refused alike, with
  the same reason.
- **The player is never run:** across a long headless run, the controller
  never produces an act for the player character.
- **Budgets hold:** no agent exceeds its tier's thinking budget in any
  turn (counted, not timed).
- **Traits matter:** in a scenario run many times with varied starts,
  agents with high altruism share food measurably more often than agents
  with low altruism. A statistical test, not replay.
- **Beliefs, not truth:** an agent who wrongly believes a door is locked
  does not try it, even though the world says it is open.
- **Tier changes keep identity:** promote and demote an agent; their world
  id, genome, relationships and memories by id survive.

## 10. Proposal

1. The Mind in Jesse's three parts: genome, personality, knowledge, with
   current state, goals and tier beside them.
2. The genome is a fixed binary layout with a text form for sharing (his
   "string"), holding potentials; current scores sit in the sheet.
3. Four tiers by capacity, the player character as the fourth: a full Mind
   that the controller never runs.
4. The controller of his notes: a domain state machine, candidate acts
   scored by utility from traits, state and goals, budgets per turn.
5. One action interface for every agent.

Focus as the thinking budget: Jesse calls Focus "the stamina of the mind"
(2026-12-22). A natural fit is that slow thinking (planning, reflection)
spends Focus, so a tired agent falls back on habit and notices less, since
Perception falls with Focus. This links the controller's budgets to a
value the player can see on the character sheet. To try in Sprint 3.

## 11. Open questions

1. Settled 2026-12-22, his words "Short fixed list": a short list of
   trait dimensions fixed in the engine (altruism to sadism, introvert to
   extrovert, honesty, bravery, curiosity and a few values); universes
   hide or add, as with skills.
2. Settled 2026-12-22. Asked whether the player can switch to another
   Cast member (no, any time by mind swap, or only as a successor), Jesse
   answered: "Only as successor or with powers. The exception may be
   tactical mode where the pc is part of an xcom like term mechanic."
   Read "term" as team, and "with powers" as an ability such as
   possession, which would come with magic and psychics later. So the
   player character changes only when a successor takes over or a power
   allows it; a tactical mode may let the player direct a squad, XCOM
   style. Asked how that fits modes being "Interface only" (orders, or
   direct control), he picked "Orders" (the option's label): squadmates
   keep their own minds, and tactical mode is an interface for giving them
   direct orders each turn, so modes stay interface only (18). That a
   squadmate with low morale or loyalty could refuse an order is our
   suggestion, not yet his. He added the same day: "This is good becuase
   a construction crew and adventuring team or a tactical all work the
   same way." So group orders are one mechanic, for a work crew, an
   adventuring party or a tactical squad.
3. His open questions on the weighted graph (directed, a set of weights per
   edge) stay with Sprint 9's experiments, as the plan says.

## 12. End goal and extension options

Needed: the Mind, tiers, the controller with domains and budgets, the
action interface, the agent inspector.

Extension options: universes add trait dimensions to the engine's short
fixed list, needs and agent
templates; the VM (25) as a cheaper or richer scorer; deeper cognition
(the plan's Could); traits that change with experience or across
generations.

## Sources

- Jesse's agent architecture notes in this repo
  (`docs/research/agent-architecture-notes.md`, sections 3, 6 and 7).
- [Inside the AI of S.T.A.L.K.E.R. (Game Developer interview)](https://www.gamedeveloper.com/game-platforms/interview-inside-the-ai-of-i-s-t-a-l-k-e-r-i-).
- CDDA NPC personality and opinions, Dwarf Fortress personality, The Sims'
  advertised actions, utility AI: general knowledge, not checked against a
  source for this note.

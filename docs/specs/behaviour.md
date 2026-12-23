# Minds and hand-written behaviour

Version 1. Status: draft for Jesse (Sprint 3). Design notes 21, 7, 29;
Jesse's agent notes, phases 1 and 2 (`docs/research/agent-architecture-notes.md`,
section 13). Parts marked "ours" are our proposals.

What Sprint 3 builds of the minds: creatures' hard-coded behaviours, the
agent controller (a domain state machine and decision trees, Jesse's
phase 2), per-turn thinking budgets, and the trial of Focus as the
thinking budget (note 21). Memories, beliefs at length, relationships and
history are Sprint 9; the behaviour VM is Sprint 10.

## 1. Who thinks

- **The player character** is never run by the controller (Jesse,
  2026-12-21: "Game play IS the simulation"). Its acts come from the
  player through the same action interface ([verbs.md](verbs.md)).
- **Agents** run the controller (section 3).
- **Creatures** run a `SimpleMind`: one of the engine's hard-coded
  behaviours, chosen by their species (Jesse, 2026-12-20: creatures'
  "minds are much simpiler with hard coded behaviors").

## 2. Creatures' behaviours

An engine list; a species picks one and sets its integer parameters
(ours for the list):

| Behaviour | Parameters | What it does |
| --- | --- | --- |
| `wander` | radius | moves at random near its home |
| `graze` | radius, food terrain | wanders and stops on food |
| `flee` | from (subtypes), distance | keeps away from what it fears |
| `hunt` | prey (types or subtypes), range | closes and attacks prey |
| `guard` | radius | attacks anything hostile inside its radius |
| `follow` | leader | stays near its leader (a pet, a pack) |

Every behaviour also has `flee_below`, per-mille of HP: below it the
creature flees whatever hurt it (ours). Raising a creature to an agent
swaps its `SimpleMind` for a `Mind` ([entity-model.md](entity-model.md),
section 3).

## 3. The agent controller

**The Mind, in Sprint 3** (note 21's parts that the controller reads):

| Part | Sprint 3 contents |
| --- | --- |
| traits | the engine's short fixed list (Jesse, "Short fixed list"): altruism (to sadism), extroversion, honesty, bravery, curiosity; integers from -100 to 100 (ours) |
| state | fear and anger, 0 to 100 (ours), plus the pools and conditions it already has |
| goals | a short ranked list, each a verb and a target (ours) |
| tier | background, named, Cast, player (note 21) |
| seen | the last place it saw or heard each actor, by world id, this turn and the last (ours: a stand-in for Sprint 9's memories, so it acts on what it perceived, not on the world's truth) |

**Domains** (note 21): survival, work, trade, social, combat, rest,
travel. The domain state machine is engine code (ours). Sprint 3 builds
combat, survival (fleeing and hiding), rest and travel; the others idle.
Transitions (ours): a hostile seen moves an agent to combat if `bravery`
plus its odds is 0 or more, else to survival; no hostile seen or heard for
10 turns returns it to its goal's domain.

**Decision trees as data** (ours; the open question below): a tree is a
record (kind `behaviour`) for one domain, made of engine node types,
engine conditions and engine verbs, so a universe can write and change
its people's behaviour without engine code, as EasyRPG does with events,
and the VM can later stand in for a tree (note 25).

```json
{
  "kind": "behaviour",
  "id": "soldier.combat",
  "domain": "combat",
  "tree": { "select": [
    { "if": { "hp_below": 300 }, "then": { "act": "move", "target": "away_from_attacker" } },
    { "if": { "has": "ranged_ready" },
      "then": { "score": [
        { "act": "fire", "target": "nearest_hostile", "base": 50,
          "traits": { "bravery": 20 } },
        { "act": "move", "target": "nearest_cover", "base": 30,
          "traits": { "bravery": -30 } } ] } },
    { "act": "attack", "target": "nearest_hostile" } ] }
}
```

- **Node types:** `select` (the first child whose `if` holds), `score`
  (the child with the highest utility), `act` (a verb, a target, and
  parameters).
- **Utility** = `base` + the sum of each trait times its weight / 100 +
  the same for state values; ties go to the first child (ours).
- **Conditions** are an engine list with integer parameters (ours):
  `hp_below`, `pool_band`, `sees_hostile`, `heard_hostile`, `has`,
  `in_reach`, `ally_down`, `ordered`, `outnumbered`.
- **Targets** are an engine list (ours): `nearest_hostile`,
  `weakest_hostile`, `attacker`, `order_target`, `nearest_cover`,
  `away_from_attacker`, `self`.
- An agent template names a tree per domain; every act a tree picks
  goes through `can` and `submit` like the player's ([verbs.md](verbs.md)).

**Open for Jesse:** he called the state machine and trees "only
suggesting" (2026-12-23) and asked for our own design. Our proposal,
offers scored by utility with HTN-style plans later, is in
[../research/mind-architecture.md](../research/mind-architecture.md); this
section is rewritten once he picks.

## 4. Squad orders

Jesse (2026-12-22, "Orders"): a squadmate keeps its own mind and gets
orders. An `order` act ([verbs.md](verbs.md)) puts a goal at the top of
the squadmate's list; its trees read it through `ordered` and
`order_target`. A squadmate refusing an order is our suggestion and waits
for morale (Sprint 9).

## 5. Thinking budgets and Focus

**Budgets** are counted, not timed (note 21's test): a step is one tree
node visited or one path-search node expanded. Per turn (ours):
background 32, named 128, Cast 512.

**Fast and slow** (note 21's modes): fast thinking re-runs last turn's
chosen branch while its conditions still hold, and costs nothing (habit).
Slow thinking walks the tree from the root and plans paths, and costs
budget steps.

**The Focus trial** (note 21, "To try in Sprint 3"): slow thinking spends
Focus, 1 per 32 steps (ours). A strained agent's budget halves; an
exhausted agent thinks only fast. Since Perception falls with Focus
([attributes.md](attributes.md)), a tired agent also notices less. The
trial measures, in the fight tests, how often tired agents pick worse
acts and what it costs per turn, and the result goes into the plan for
Jesse to keep or drop.

The player character spends Focus only through its acts (aiming, ranged
attacks, study), never for thinking, since the player does the thinking
(ours).

## 6. Decision traces

Each controller-run decision keeps a trace (note 19): the domain, the
path through the tree, each condition's answer and each score. The last 8
per agent are kept in RAM, not saved (ours), for tests now and the agent
inspector later.

## 7. RAM

From note 21, measured in Sprint 3: a background agent's Mind under 1 KB,
a named agent's under 8 KB (without Sprint 9's memories and ties).

## 8. Tests

- Over a long headless run, the controller never produces an act for the
  player character.
- No agent passes its tier's budget in any turn.
- Bravery matters: over many seeded starts, agents with bravery 80 stay
  and fight measurably more often than agents with bravery -80, who flee
  (a statistical test, as note 21 says, not replay).
- An agent that hasn't seen or heard a hidden enemy doesn't target it.
- The same act from a tree and from the player is accepted or refused
  alike.
- A creature with `flee_below` 250 flees once its HP drops under a
  quarter.
- **The fight (the plan's done-when, our reading):** a test campaign
  plays out, headless and turn by turn, a fight between two agents with
  hand-written trees and one between an agent and a creature, and tests
  check that it ends (a death, an incapacitation or a flight), every act
  was valid, every point of damage is accounted for, and each step can be
  explained from its trace. We read the plan's "two creatures" as any two
  living beings, since it was written before the objects, creatures and
  agents split (2026-12-20).

## 9. Versions

This is behaviour 1. A tree's node types, conditions and targets are
engine lists; adding one raises the version.

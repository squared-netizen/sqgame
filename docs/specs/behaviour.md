# Minds and hand-written behaviour

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept behaviour"),
including the parts marked ours, built on his pick "Scored offers". Design notes 21, 7, 29;
Jesse's agent notes, phases 1 and 2 (`docs/research/agent-architecture-notes.md`,
section 13). Parts marked "ours" are our proposals.

What Sprint 3 builds of the minds: creatures' hard-coded behaviours, the
agent mind (offers scored by utility, Jesse's pick of 2026-12-23), per-turn thinking budgets, and the trial of Focus as the
thinking budget (note 21). Memories, beliefs at length, relationships and
history are Sprint 9; the behaviour VM is Sprint 10.

## 1. Who thinks

- **The player character** is never run by the mind (Jesse,
  2026-12-21: "Game play IS the simulation"). Its acts come from the
  player through the same action interface ([verbs.md](verbs.md)).
- **Agents** run the mind of section 3.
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

## 3. The agent mind: scored offers

Jesse picked "Scored offers" (2026-12-23) over his earlier state machine
and decision trees ("i was only suggesting"). Research and reasons:
[../research/mind-architecture.md](../research/mind-architecture.md).
Everything in this section beyond that choice is ours.

**The Mind, in Sprint 3** (note 21's parts that the mind reads):

| Part | Sprint 3 contents |
| --- | --- |
| traits | the engine's short fixed list (Jesse, "Short fixed list"): altruism (to sadism), extroversion, honesty, bravery, curiosity; integers from -100 to 100 (ours) |
| state | fear and anger, 0 to 100 (ours), plus the pools and conditions it already has |
| goals | a short ranked list, each a verb and a target (ours) |
| tier | background, named, Cast, player (note 21) |
| seen | the last place it saw or heard each actor, by world id, this turn and the last (ours: a stand-in for Sprint 9's memories, so it acts on what it perceived, not on the world's truth) |

**Signals.** Everything the mind can weigh is a named integer signal from
an engine list: each trait, fear, anger, a pool's band, HP per-mille,
`hostiles_seen`, `allies_seen`, `odds` (its own threat against the
hostiles it sees, in steps of the resolution scale), `distance_to`
(target, in steps), `in_cover`, `ordered`, `has_ranged_ready`. The list of
signal kinds is fixed in the engine. Traits are one kind, read by trait
id: the engine's short fixed list, plus any a universe adds (note 21,
section 8: "a universe can hide them and add its own trait dimensions",
as with skills). So a universe trait is weighed with no engine change
(our reading of the two together). Sprint 9 adds
memories and relationships as signals ("trust in Mara").

**Offers.** Candidate acts come from what the agent perceives and wants,
not from a fixed list per agent:

| Source | Offers in Sprint 3 |
| --- | --- |
| a hostile seen | `attack`, `fire`, `throw`, `aim` at it; `move` toward it |
| a hostile seen or heard | `move` away (flee), taking cover via a cover cell |
| a cover cell in sight | `move` to it |
| an order | the ordered act, in band `order` |
| a goal | its verb on its target, in band `goal` |
| the agent itself | `wait`, `first_aid` on itself, `stance` |
| idle | `wander` near its post, `wait` |

An offer is a record (kind `offer`) naming its source, a verb and target
from the verb table ([verbs.md](verbs.md)), a band and its
considerations. Items, places and beings name the offers they make, so new
content brings its own behaviour (The Sims' advertisements, Versu's
practices). Each offer is checked with `can` before scoring, so an offer
the agent can't take never wins.

**Considerations.** One signal through an integer curve, times a weight:

```json
{
  "kind": "offer",
  "id": "core.attack_hostile",
  "source": "hostile_seen",
  "act": "attack",
  "target": "source",
  "band": "emergency",
  "base": 400,
  "considerations": [
    { "signal": "bravery", "curve": [[-100, 0], [0, 500], [100, 1000]], "weight": 300 },
    { "signal": "odds",    "curve": [[-6, 0], [0, 500], [6, 1000]],     "weight": 400 },
    { "signal": "hp_permille", "curve": [[0, 0], [300, 200], [1000, 1000]], "weight": 200 },
    { "signal": "distance_to", "curve": [[1, 1000], [10, 0]],           "weight": 100 }
  ]
}
```

- A curve is a list of integer points, read piecewise linear between
  them and flat beyond the ends; its output is per-mille.
- An offer's score is `base + sum(curve(signal) * weight / 1000)`, all
  integers.
- **Bands** come first (Kevin Dill's dual utility): reflex, emergency,
  order, need, goal, idle. The mind takes the highest band that has any
  offer it can take, then the best score inside it. So fleeing a fight
  beats tidying up, whatever the scores.
- **Ties** go to the offer listed first, then the lower target world id,
  so the same state always gives the same choice. No dice (Jesse,
  "No dice").

**Domains** (note 21's survival, work, trade, social, combat, rest,
travel) stay, as the filter on which offers are scored, not a hand-wired
state machine. Each offer belongs to a domain; while hostiles are seen
the mind scores combat and survival offers and its reflexes; otherwise
the domain of its top goal. The domain changes when a winning offer
belongs to another one, so no transitions are written (ours). Sprint 3
fills combat, survival, rest and travel.

**Plans** for long goals (a task broken into subtasks, HTN style, as data)
come in Sprint 9 with practices, dramas and relationships. Sprint 3's
goals are single acts.

Every act the mind picks goes through `can` and `submit`, like the
player's ([verbs.md](verbs.md)).

## 4. Squad orders

Jesse (2026-12-22, "Orders"): a squadmate keeps its own mind and gets
orders. An `order` act ([verbs.md](verbs.md)) gives the squadmate an
offer in band `order`, which beats its own needs and goals but not its
reflexes or an emergency (ours). A squadmate refusing an order is our suggestion and waits
for morale (Sprint 9).

## 5. Thinking budgets and Focus

**Budgets** are counted, not timed (note 21's test): a step is one offer
scored or one path-search node expanded. Per turn (ours):
background 32, named 128, Cast 512.

**Fast and slow** (note 21's modes): fast thinking repeats last turn's
winning offer while it is still on offer, still passes `can` and nothing
new is seen, and costs nothing (habit). Slow thinking gathers and scores
the offers and plans paths, and costs budget steps. A background agent
scores only its top band's offers; when its budget runs out, the best
offer scored so far wins (ours).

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

Each decision keeps a trace (note 19), the score sheet: the domain, the
band, every offer scored, each consideration's signal, curve output and
weight, each score and the winner. The last 8
per agent are kept in RAM, not saved (ours), for tests now and the agent
inspector later.

## 7. RAM

From note 21, measured in Sprint 3: a background agent's Mind under 1 KB,
a named agent's under 8 KB (without Sprint 9's memories and ties).

## 8. Tests

- Over a long headless run, the mind never produces an act for the
  player character.
- No agent passes its tier's budget in any turn.
- Bravery matters: over many seeded starts, agents with bravery 80 stay
  and fight measurably more often than agents with bravery -80, who flee
  (a statistical test, as note 21 says, not replay).
- An agent that hasn't seen or heard a hidden enemy doesn't target it.
- The same act from the mind and from the player is accepted or refused
  alike.
- Bands: an agent with an order and a hostile in reach attacks (emergency
  beats order); with an order and no hostile, it obeys.
- The same state gives the same choice every time, and the trace's
  scores add up to the winner's score.
- A universe that adds a trait and one consideration on an existing offer
  changes choices without an engine change.
- A creature with `flee_below` 250 flees once its HP drops under a
  quarter.
- **The fight (the plan's done-when, our reading):** a test campaign
  plays out, headless and turn by turn, a fight between two agents with
  data offers and one between an agent and a creature, and tests
  check that it ends (a death, an incapacitation or a flight), every act
  was valid, every point of damage is accounted for, and each step can be
  explained from its trace. We read the plan's "two creatures" as any two
  living beings, since it was written before the objects, creatures and
  agents split (2026-12-20).

## 9. Versions

This is behaviour 1. Signals, bands, offer sources and domains are
engine lists; adding one raises the version. Offers and curves are
universe data.

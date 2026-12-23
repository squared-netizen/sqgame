# Verb table and acts

Version 1. Status: draft for Jesse (Sprint 3). Design notes 29, 16, 21.
Parts marked "ours" are our proposals, including every cost. Step costs and
action point debt fixed 2026-12-23 to match the accepted attributes spec.

The engine's fixed verbs: what each one needs, what it costs and what it
does, for the player character, NPCs and creatures alike (note 21: one
action interface). Key bindings, swipe keys and menus point at verbs and
are data (note 29); the verbs are engine code, and data can't add one.

## 1. An act

```text
Act      verb, actor (world id), targets (world ids or points),
         parameters (integers: a direction, a count, a maneuver, a pocket)
Check    valid | blocked_by_state | blocked_by_need, with a reason id
Result   done (action points spent) | failed (reason, nothing spent)
         | alternate (another act to run instead)
```

- `can(actor, act) -> Check` is the one precondition check (note 29).
  The HUD shows its reason for the player; the agent model reads the same
  answer, so the player and an NPC with the same sheet get the same
  check (note 21's test).
- `submit(actor, act)` checks, then runs the verb through the game loop
  (note 16), which charges its action points, applies its effects through
  the owning systems and records practice.
- A failed act costs nothing (note 16).
- Reasons are an engine list of ids with text a universe can phrase
  (ours): asleep, restrained, no free hand, out of reach, too heavy, no
  ammunition, pocket full, can't see target, not enough action points,
  and so on.

## 2. Action points

An act costs action points from the actor's budget
([attributes.md](attributes.md), section 6). An actor with any points
left may start any act; if the act costs more than it has, its points go
below zero and the debt comes off its next turn's budget, as CDDA lets
moves go negative (ours). So a being with 90 points can still swing a
100-point weapon, and an act longer than a whole turn, like first aid,
runs on through the next turns. An actor at zero or below acts no more
this turn, and has no points left for reactions
([resolution.md](resolution.md): "reaction limit is determined by
remaining ap").

## 3. The Sprint 3 verbs

Costs are defaults a universe may tune (ours).

| Verb | Targets and parameters | Cost | Checks | Effect, owner |
| --- | --- | --- | --- | --- |
| `move` | a direction (8, and up and down), walk or run | a step's cost from speed ([attributes.md](attributes.md): 71 walking, 28 running for an average person) × the cell's move cost / 100; doubled squeezing | can walk; the cell and the footprint fit (13) | moves one step; alternates below (13) |
| `wait` | | the rest of the budget | | ends the turn |
| `attack` | a target, a maneuver, a part | the weapon's `ap_cost`, or 100 unarmed | can see or knows where; in reach | `melee_attack` ([resolution.md](resolution.md)) |
| `fire` | a target point, shots, aim | the weapon's `ap_cost` per shot | has a ranged weapon with ammo; can see (direct) | `ranged_attack` |
| `throw` | an item, a target point | 100 | holding it; can see | ranged attack by `throwing` |
| `aim` | a target | 25 per step | holding a ranged weapon | adds aim (resolution, section 5) |
| `reload` | a weapon or magazine, ammo | 100 per magazine, or 25 per round loaded singly | ammo fits | moves rounds (8) |
| `unload` | a weapon or magazine | 50 | | moves rounds to a pocket or the ground (8) |
| `wield` | an item | 50 | free hands (8) | wields it |
| `unwield` | | 25 | | puts it away or drops it |
| `wear` | an item | 100, or the armour's own | fits the body; layer free (8) | wears it |
| `take_off` | an item | 100 | | |
| `pick_up` | an item on the ground | 50 | reach; carry and pocket limits (8) | to a pocket or hand |
| `drop` | an item | 25 | | to the actor's cell |
| `put` | an item, a pocket | 50 | pocket limits | |
| `take` | an item from a pocket | 50 | | |
| `open`, `close` | a door, hatch or container | 100 | reach; not locked (to open) | changes the cell or item's state (3, 8) |
| `stance` | a default reaction | 0 | | sets the stance (resolution, section 6) |
| `board`, `leave` | a vehicle part (a seat, a station) | 100 | a free seat in reach | in or out of a vehicle (9) |
| `drive` | throttle (-1, 0, +1), steer (-3 to +3 steps) | 100 | at the controls | sets the vehicle's next move ([vehicles.md](vehicles.md)) |
| `first_aid` | a target, a body part | 300 | has a kit item, or bare hands at -4 (ours) | treats wounds and bleeding by outcome ([damage.md](damage.md), section 7) |
| `order` | a squadmate, an act | 25 | a squad (note 21) | the squadmate's controller gets the act as a goal |

Reactions (dodge, roll with it, counter) are not verbs: they are answers
inside an attack, paid from the points left ([resolution.md](resolution.md),
section 4).

## 4. Alternates

Nystrom's alternates (note 16): a `move` into a closed door becomes
`open`; into a hostile actor becomes `attack` with the wielded weapon;
into a vehicle seat becomes `board`; into a cell that leads off the grid
through an opening becomes the crossing ([entity-model.md](entity-model.md),
section 7). Into a neutral actor it is blocked, with the reason "someone
in the way" (ours).

## 5. Later verbs

Note 29's other verbs (eat, drink, use, activate, talk, give, craft,
design, construct, read, sleep) come with their systems. Adding one is an
engine change (note 29).

## 6. Tests

- For each verb, a valid case and each blocked class, run for the player
  character and an NPC with the same sheet: the same check and reason.
- A failed act spends no action points.
- An actor with 30 points left can still take a 71-point step; it starts
  its next turn 41 points short.
- An average person walks 14 steps in 10 turns on open ground, as their
  walking speed says.
- `move` into a closed door opens it; into a hostile actor attacks it.
- Loading data that names a verb the engine doesn't have fails with the
  file and line.

## 7. Versions

This is verbs 1. A verb's id is saved in queued acts and squad orders;
adding a verb raises the version.

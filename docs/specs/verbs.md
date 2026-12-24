# Verb table and acts

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept verbs"), including
the parts marked ours, with his notes of 2026-12-23 folded in ([../research/verbs-notes.md](../research/verbs-notes.md)). Design notes 29, 16, 21.
Parts marked "ours" are our proposals, including every cost. Step costs and
action point debt fixed 2026-12-23 to match the accepted attributes spec;
step debt added 2026-12-23 (Jesse, "Yes, step debt"); alternating
diagonal steps added the same day (Jesse, "do alternating").

The engine's fixed verbs: what each one needs, what it costs and what it
does, for the player character, NPCs and creatures alike (note 21: one
action interface). Key bindings, swipe keys and menus point at verbs and
are data (note 29); the verbs are engine code, and data can't add one.

## 1. An act

```text
Act      verb, actor (world id), targets (world ids or points),
         parameters (integers: a direction, a count, a maneuver, a pocket)
Check    valid | blocked_by_state | blocked_by_need, with a reason id
Result   done | failed (reason); both spend the act's action points
```

- `can(actor, act) -> Check` is the one precondition check (note 29).
  The HUD shows its reason for the player; the agent model reads the same
  answer, so the player and an NPC with the same sheet get the same
  check (note 21's test).
- `submit(actor, act)` checks, then runs the verb through the game loop
  (note 16), which charges its action points, applies its effects through
  the owning systems and records practice.
- An act costs its action points whether it succeeds or fails: "An act
  has an AP cost whether successful or not. the action economy determines
  what can be done per turn." (Jesse, 2026-12-23). An act whose check
  refuses it never runs, so it costs nothing (ours).
- Reasons are an engine list of ids with text a universe can phrase
  (ours): asleep, restrained, no free hand, out of reach, too heavy, no
  ammunition, pocket full, can't see target, not enough action points,
  and so on.

## 2. Action points

An act costs action points from the actor's budget
([attributes.md](attributes.md), section 6). A short act needs its full
cost from the points left this turn; with too few, it is refused with
"not enough action points" and the actor waits for its next turn. Only an
activity or a step may take its actor below zero, and the debt comes off
the next turn's budget ("Only activities", Jesse, 2026-12-23, widened to
steps the same day: "Yes, step debt").

**Step debt** (Jesse, 2026-12-23): a `move` step may start with any
points left above zero, and what it still owes comes off the next turn.
So a walker covers its real speed on whole 1 m cells over time: an
average person (71 points a step) takes 2, 1, 2, 1, 2 steps in the first
five turns and about 141 steps in 100 turns, 1.4 m a second. Nothing
unspent is ever saved, only owed. A step never becomes an activity,
however costly its cell. A mind weighs an act it can't afford yet
against the ones it can, and waits for it rather than spending its last
points on a lesser act (ours). An act that costs
more than the actor's whole budget counts as an activity, and starts only
at the top of a turn (ours), so a being with 90 points a turn can still
swing a 100-point weapon. Steps are the exception above. An actor at zero or below acts no more
this turn, and has no points left for reactions
([resolution.md](resolution.md): "reaction limit is determined by
remaining ap").

**Diagonal steps** (Jesse, 2026-12-23: "after the first square", "like a
tabletop", "do alternating"): diagonals alternate normal and double cost,
the tabletop rule. The first diagonal of a walk costs as a straight step,
the next double, then normal, then double (71, 142, 71, 142 at Speed 10),
so a long diagonal walk averages 1.5 times a straight step. Straight steps
between keep the count; any other act, or a turn without a step, ends the
walk and resets it (ours).

**Activities** are acts that run past the actor's turn (first aid, a
long reload, later crafting). "An activity can incur the point debit, but
it should be able to be canceled like cdda." (Jesse, 2026-12-23). Its
actor can cancel it at the start of any turn, keeping what is done and
losing the points spent; the game asks the player whether to go on when
a threat comes into view, as CDDA does (ours). An NPC's mind decides the
same question.

## 3. The Sprint 3 verbs

Costs are defaults a universe may tune (ours).

| Verb | Targets and parameters | Cost | Checks | Effect, owner |
| --- | --- | --- | --- | --- |
| `move` | a direction (8, and up and down), walk or run | a step's cost from speed ([attributes.md](attributes.md): 71 walking, 28 running for an average person) × the cell's move cost / 100; doubled squeezing | can walk; the cell and the footprint fit (13) | moves one step; alternates below (13) |
| `wait` | | the rest of the budget | | ends the turn |
| `attack` | a target, a maneuver, a part | the weapon's `ap_cost`, or the natural attack's (placeholders: a fist 30, an untrained kick 45; Jesse, 2026-12-24: "even an untrained combatant can throw more then 1 punch a sec") | can see or knows where; in reach | `melee_attack` ([resolution.md](resolution.md)) |
| `fire` | a target point, shots, aim | the weapon's `ap_cost` per shot | has a ranged weapon with ammo; can see (direct) | `ranged_attack` |
| `throw` | an item, a target point | 100 | holding it; can see | ranged attack by `throwing` |
| `aim` | a target | 25 per step | holding a ranged weapon | adds aim (resolution, section 5) |
| `reload` | a weapon or magazine, ammo | 100 per magazine, or 25 per round loaded singly | ammo fits | moves rounds (8) |
| `unload` | a weapon or magazine | 50 | | moves rounds to a pocket or the ground (8) |
| `wield` | an item | 50 | free hands (8) | wields it |
| `unwield` | | 25 | | puts it away or drops it |
| `wear` | an item | CDDA's wear cost for our one-second turn: 50 + volume ml / 20 (at most 300) + mass g / 50 (at most 300), × 3/2 skin-tight, 2/3 outer, 1/2 strapped, × encumbrance / 10 past 10; past a turn's points an activity, worn when it ends (Jesse, 2026-12-24: "Putting on a full riot suit should be more an activity then an action, taking several turns") | fits the body; layer free (8) | wears it |
| `take_off` | an item | half its wear cost; an activity past a turn's points | | |
| `pick_up` | an item on the ground | 20 + volume ml / 25 (at most 80) + mass g / 100 (at most 80); doubled `slippery`, +20 `tiny`, +15 with a weapon in hand (CDDA's handling cost; Jesse, 2026-12-24: "picking up a pipe should take less than turn": a pipe is 67) | reach; carry and pocket limits (8) | to a pocket or hand |
| `drop` | an item | 25 | | to the actor's cell |
| `put` | an item, a pocket | 50 | pocket limits | |
| `take` | an item from a pocket | 50 | | |
| `open`, `close` | a door, hatch or container | 100 | reach; not locked (to open) | changes the cell or item's state (3, 8) |
| `stance` | a default reaction | 0 | | sets the stance (resolution, section 6) |
| `inspect` ('x') | a cell or anything in sight | 0 (ours); 100 to inspect its features, a close look (param 1; Jesse, 2026-12-24, a placeholder) | can see it, or remembers it | describes what it is: a record's description, plus what the actor's skills and knowledge tell (a medic sees wounds, a mechanic a failing part; ours) |
| `peek` ('X') | a direction past a corner or doorway | 25 (ours) | standing beside the corner | shows what the actor would see from the next cell without moving there; the actor counts as looking out, not stepping out (ours) |
| `board`, `leave` | a vehicle part (a seat, a station) | 100 | a free seat in reach | in or out of a vehicle (9) |
| `drive` | throttle (-1, 0, +1), steer (-3 to +3 steps) | 100 | at the controls | sets the vehicle's next move ([vehicles.md](vehicles.md)) |
| `first_aid` | a target, a body part | 300 | has a kit item, or bare hands at -4 (ours) | treats wounds and bleeding by outcome ([damage.md](damage.md), section 7) |
| `order` | a squadmate, an act | 25 | a squad (note 21) | the squadmate's controller gets the act as a goal |

Reactions (dodge, roll with it, counter) are not verbs: they are answers
inside an attack, paid from the points left ([resolution.md](resolution.md),
section 4).

## 4. Movement only, no bumping

"no bumping. I disliked that mechanic in cdda. ir got me in trouble
serval time. All actions are deliberate with the exception of movement."
(Jesse, 2026-12-23). A `move` never turns into an attack, boarding or any
other act. Moving into any being, friend or foe, or into a seat, is
blocked with the reason "someone in the way" or "can't walk there"; the
player attacks or boards on purpose.

What a move still does, because it is movement:
- Onto stairs, a ladder or a ramp: the mover goes up or down ("A move or
  bump onto a stairwell should move the one up or down a stairwell").
- Into a cell that leads off the grid through an opening: the crossing
  ([entity-model.md](entity-model.md), section 7).
- Through an open doorway: the mover walks through. A closed door blocks
  the move ("the door is closed: open it first", since Jesse's play of
  2026-12-24 read only "can't walk there") until the actor opens it on
  purpose with `open` ("Only open doorways", Jesse, 2026-12-23).

## 5. Later verbs

Note 29's other verbs (eat, drink, use, activate, talk, give, craft,
design, construct, read, sleep) come with their systems. Adding one is an
engine change (note 29).

## 6. Tests

- For each verb, a valid case and each blocked class, run for the player
  character and an NPC with the same sheet: the same check and reason.
- A failed act spends its action points; a refused one spends none.
- A cancelled activity keeps its progress and doesn't refund its points.
- An actor with no points left can't take a step; it is refused and
  costs nothing. With 30 points left it takes a 71-point step and owes
  41 next turn. A 300-point first aid started at the top of a 100-point
  turn runs three turns.
- A being with 90 points a turn swings a 100-point weapon from the top of
  its turn and starts the next turn 10 points short.
- An average person walks 2, 1, 2, 1, 2 steps in the first five turns on
  open ground and 140 to 142 steps in 100 turns, 1.4 m a second (step
  debt, Jesse, 2026-12-23). Unspent points never carry to the next turn
  (Jesse, 2026-12-23: "No carry over points. only debit.").
- `move` into a hostile actor or a seat is refused and costs nothing; it
  never attacks or boards. `move` onto stairs changes storey.
- `inspect` on a creature gives its description; a mechanic inspecting a
  damaged vehicle part learns its condition, an unskilled actor doesn't.
- Loading data that names a verb the engine doesn't have fails with the
  file and line.

## 7. Versions

This is verbs 1. A verb's id is saved in queued acts and squad orders;
adding a verb raises the version.

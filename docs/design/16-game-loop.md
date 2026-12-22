# 16. The game loop and actions

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 16 in the plan's Sprint 1.

The loop that takes an act from any actor, the player's from the HUD and
everyone else's from the agent model, runs it, charges its time, applies
its effects, and moves the clock.

## 1. Jesse's vision

> we need standars verbs like cdda uses. relead, unlead, wear, wield, etc.
> (Sprint 11 note)

Action verbs are hard-coded in the engine (2026-12-21). One agent model:
the player's choices go through the same action checks as an NPC's (his
agent notes).

## 2. What exists

**CDDA** (`game.cpp`, `do_turn.cpp`, `handle_action.cpp`; about 18,800
lines): about 153 action ids; the player's actions handled in a long
switch, NPCs' elsewhere.

**Nystrom's game loop:** actions as objects with `perform()` returning
success, failure (no time spent) or an alternate (walk into a door, open
it); one path for hero and monsters; the engine returns to the UI when the
hero has no queued action.

**GridWorld:** a screen state machine for menus; each timed action runs
the critter systems and `realm.process()`.

## 3. Responsibilities

Run acts: check (29's verb rules), perform, follow alternates, charge
time, apply effects through owning systems, record practice (29) and
history (22), and trace (19). Ask the scheduler (6) whose turn it is.

It must never let the player's act skip the checks an NPC's would face.

## 4. Data

```text
Act      verb, actor, targets, parameters
Result   done (time spent), failed (reason, no time), alternate (act)
```

## 5. Inputs and outputs

Takes acts from `submit` (21); calls owning systems to apply effects;
returns to the frontend when the player character has no act queued.

## 6. Equivalence classes and transitions

Act outcome: done, failed, alternate. Loop state: waiting for the player,
running actors, at the boundary.

## 7. Boundaries

21 chooses, 29 checks, 6 schedules, 10, 11, 8 and others apply effects,
18 shows results and blocked reasons.

## 8. How the editor controls it

The debug console runs any act as any actor and shows the result and
trace.

## 9. Tests that prove it

Each verb's done, failed and alternate cases; failed acts cost no time;
the same act gives the same check result for the player and an NPC; the
loop returns to the frontend when the player has nothing queued.

## 10. Proposal

Nystrom's actions with alternates over the engine's verb table, one path
for every actor.

## 11. Open questions

None for Jesse; verbs are listed in note 29.

## 12. End goal and extension options

Needed as above. Extension: new verbs are engine changes.

## Sources

- [Bob Nystrom, A Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/).
- CDDA `src/action.h`, read 2026-12-22.
- GridWorld README in this repo.

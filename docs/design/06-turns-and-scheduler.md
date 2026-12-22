# 6. Time, turns and the scheduler; weather

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 6 in the plan's Sprint 1.

How time passes: the turn, who acts when, timed events, the threads that
run dramas and the macro levels, and the turn boundary where their results
land. Weather and the calendar ride on the same clock.

## 1. Jesse's vision

Hard constraint: play is turn-based everywhere, space included
(2026-12-17). Dramas run "in the background on another thread at computer
speed" (2026-12-20), handing their results to the world only at a turn
boundary (agreed 2026-12-20). Travel fast-forwards until a choice is
needed or an event fires (2026-12-18).

## 2. What exists

**CDDA:** one turn is one second; creatures have moves (100 a turn at
normal speed) and act while they have them; `game::do_turn()` advances the
clock, then weather, timed events, item wakeups, NPCs, monsters and the
player's input, all in one function on one thread.

**The energy system** (Angband, and Bob Nystrom's "A Turn-Based Game
Loop"): each actor gains energy each pass, faster actors more; acting
spends it; one code path for the hero and monsters; the UI hands the
hero's next action to the engine, which returns when it has none, so the
engine never waits on input. Actions return success, failure (no time
spent) or an alternate action (walking into a door opens it).

**squared** (earlier research): the model runs on its own thread; the
turn is a model tick; `time::DeadlineQueue` holds timed events without
allocating; the screen reads the model's latest state through the
Telegraph.

**CDDA weather:** region settings give base temperature, humidity,
pressure and wind; a generator varies them through the seasons.

## 3. Responsibilities

- The clock: turns (one second each, CDDA's choice), the calendar and
  seasons per world.
- Who acts: one queue ordered by Speed, like CDDA (Jesse, 2026-12-22,
  "queue."; not phases). CDDA-style moves per turn from speed (29's derived value),
  which Jesse calls action points: "A per turn budget that renews at the
  beginning of the beings next turn" (2026-12-22; 10). Points left at the
  end of a being's own acts pay for its reactions until its next turn.
  Speed sets the budget (Jesse, 2026-12-22, picking "From Speed"), so
  moves and action points are one number; fatigue and injury can lower
  it.
  one queue for every actor.
- Timed events: a deadline queue.
- **The turn boundary:** the one point each turn when worker threads'
  results (dramas, macro levels) are applied, in a fixed order.
- Worker threads (Jesse, 2026-12-22, replacing his earlier "One each"):
  "lets split the difference. We share logically compatible system on one
  thread and split out background processes. For example the pc and its
  reality bubble should NEVER wait on a background system." and, on
  choosing threads by the phone's core count, "i like the core count idea
  if its works." Background workers step on their own schedule against a
  snapshot and hand results over at the turn boundary; they never share
  writable state.
- **The bubble never waits.** The player character and the reality bubble
  never block on a background system, at a boundary or anywhere else. A
  result that is not ready at a boundary lands at the next boundary it is
  ready for (Jesse, 2026-12-22, "Lands next turn"); nothing is dropped.
- Groups (accepted with group 1, 2026-12-22, "Accept group 1"): systems that read and write the
  same state share a group, and each group is one squared `ModelRunner`.
  1. **Bubble:** the turn loop, the PC, actors in the bubble, combat,
     pathfinding, sight and sound (6, 7, 10, 13, 14, 16). Always its own
     thread, the game's model.
  2. **Social:** dramas and the Cast, memories and news, relationships,
     off-bubble agent behaviour (31, 23, 24, 25). Dramas are "off stage"
     and run at computer speed, while the bubble runs on player actions
     (Jesse, 2026-12-22; note 31), which is why they never share the
     bubble's thread. They stay on the game clock ("Game clock"): never
     ahead of in-game time, and allowed to run a little behind; a drama
     that reaches the bubble catches up and then steps turn by turn with
     the player (31).
  3. **Aggregate:** the faction, empire and universe levels, history and
     off-bubble travel (28, 22, 27).
  4. **World I/O:** map generation ahead of the player and saving chunks
     (5, 15), so a new block or a save never stalls the bubble.
- Threads by core count: the same group code runs threaded or inline,
  chosen when its runner is made (squared's `ModelRunner`). With cores to
  spare every group gets a thread; with few, groups 2 to 4 share one
  background thread, run inline one after another. The bubble keeps its
  own thread either way. Whether this works on his phones is measured in
  Sprint 2.
- Fast-forward: many turns with no input, stopping on events (27).
- Weather from region settings and the season.

It must never let two threads write the same state, or let a worker
thread's result land between turn boundaries.

## 4. Data

```text
Clock        turn (64-bit), calendar per world
ActorQueue   (next act time, entity) for actors in the bubble
Deadlines    squared's DeadlineQueue: (turn, event)
Workers      per group: its runner (threaded or inline), next step
             turn, snapshot version, results ready or not
Weather      per region: temperature, humidity, pressure, wind, state
```

## 5. Inputs and outputs

Gives: `now()`, `schedule(turn, event)`, `advance()` (one turn, called by
the game loop), `fast_forward(until)`, `boundary()`. Reads acts from the
action interface (21) through the game loop (16).

## 6. Equivalence classes and transitions

Turn phases: input wait, actors acting, timed events, boundary (worker
results applied), end. Worker states: idle, stepping, results ready,
results applied. Clock modes: normal, fast-forward, paused (menus).

## 7. Boundaries

16 calls `advance`; 31 and 28 run as workers; 27 drives fast-forward; 15
saves the clock and queues.

## 8. How the editor controls it

The debug console sets the time, steps one turn, fast-forwards, pauses
workers and forces a boundary.

## 9. Tests that prove it

A worker's results never appear before a boundary (a test build traps
early writes); a faster actor acts proportionally more often over many
turns; timed events fire on their turn; fast-forward stops on each stop
condition; weather stays within region bounds across a year.

Jesse (2026-12-22), on the bubble modes: "views, but things like turns
remain constant. The number of turns a pc or npc uses changes based on
activity." A turn has one fixed length in every mode; an action's cost in
turns depends on the activity, never on the mode, which is interface only
(Jesse, 2026-12-22).

## 10. Proposal

CDDA's one-second turn with moves from speed, Nystrom's actions with
alternates and an engine that never waits on input, squared's model
thread and deadline queue, worker threads that apply results only at the
boundary.

## 11. Open questions

1. Settled 2026-12-22 (replacing his first answer, "One each"): related
   systems share a thread, background processes are split out, the PC
   and the bubble never wait on a background system, and threads follow
   the core count "if its works". The groups in section 3 are a draft for
   him to check.
2. Settled 2026-12-22, his words "Lands next turn": a background result
   not ready at a turn boundary is applied at a later boundary; the
   bubble goes on and nothing is dropped.

## 12. End goal and extension options

Needed: clock, actor queue, deadlines, workers, boundary, fast-forward,
weather. Extension: universes set day length and calendar; dimensions may
run time differently.

## Sources

- [Bob Nystrom, A Turn-Based Game Loop](https://journal.stuffwithstuff.com/2014/07/15/a-turn-based-game-loop/).
- CDDA's turn loop from the earlier research (`docs/research/sqgame.md`
  section 1.7).
- [CDDA region settings](https://docs.cataclysmdda.org/REGION_SETTINGS.html).

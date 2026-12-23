# How a mind decides: research and a proposal

Written 2026-12-23 for the behaviour spec ([../specs/behaviour.md](../specs/behaviour.md)).
Jesse asked (10:15 PM): "im not sure i was only suggesting. Make a
suggesrion of your own. You know how complicated my mind abstraction is
going to be. Think about it for what the mind object needs to do and
suggest a solution". His state machine plus decision trees (agent notes,
phase 2) was a suggestion, not a decision. This note lists what the mind
must do, what other games do, and our proposal. Everything here is ours
until he accepts it.

## 1. What the mind must do

Gathered from his agent notes (`agent-architecture-notes.md`), design note
21 and the accepted decisions:

1. **Bias, not dictate.** "Traits should bias behavior, not dictate it."
   The same situation should play out differently for a brave and a
   cowardly agent, a kind and a cruel one.
2. **Grow without rewrites.** Universes add traits, needs, value
   orientations and agent templates as data, and records are "JSON only".
   New content must change behaviour without editing every existing
   behaviour.
3. **Act on beliefs, not truth.** An agent acts on what it saw, heard or
   was told (memories and beliefs come in Sprint 9).
4. **Explain itself.** "Why did this NPC choose this action?" with the
   traits, signals, memories and costs behind it (note 19's inspector).
5. **Think within a budget.** Fast, slow and reflective thinking, with
   budgets by tier (background, named, Cast), Focus as the trial budget,
   and "the pc and its reality bubble should NEVER wait on a background
   system".
6. **Scale by detail level.** The same mind must run a passer-by cheaply,
   a Cast member deeply, and a drama off stage at a coarse time step.
7. **Hold long goals.** Cast members pursue dramas over days; workers
   run jobs; crews, parties and squads take orders ("a construction crew
   and adventuring team or a tactical all work the same way").
8. **One action interface.** Every choice goes through `can` and `submit`
   ([../specs/verbs.md](../specs/verbs.md)); the player character is never
   run by it.
9. **No dice, integers.** Choices are functions of the agent's state;
   variety comes from circumstances, not rolls.
10. **Leave room for later parts.** Relationships and history (Sprint 9),
    the behaviour VM and evolution (Sprint 10), dialogue acts, and Lua
    hooks after that.

## 2. What other games do

**Finite state machines and HFSMs.** Simple and readable; good for
animals and guards. Every transition is hand-wired, and the number of
transitions grows with every state added. Orkin built F.E.A.R. after
seeing that "the combinatorial complexity of their interactions" was the
real problem, not any one behaviour ([Orkin, GDC 2006](https://pages.cs.wisc.edu/~dyer/cs540/handouts/gdc2006_orkin_jeff_fear.pdf)).

**Behaviour trees** (the industry default). Reusable nodes, re-evaluated
each tick so a need can interrupt work; easy to build, as a colony-sim
developer found ([rubenwardy, 2022](https://blog.rubenwardy.com/2022/07/17/game-ai-for-colonists/)).
Their limits, as a utility-AI vendor puts them: trees grow fast with
inputs, reordering inputs forces redesigns, "The decision-making is locked
to the conditional nodes", and they handle many options (hundreds of
cover spots) badly ([Rasmussen](https://gamedeveloper.com/programming/are-behavior-trees-a-thing-of-the-past-);
a vendor, so biased). For sqgame the real cost is rule 2 above: a new
trait or need means editing every tree that should care about it.

**GOAP** (F.E.A.R.). Goals and actions with preconditions and effects;
A* finds the cheapest plan, so behaviour emerges from recombining actions
and replanning ("try the door, kick it, dive through the window").
Limits Orkin admits: a fixed world-state array let the planner reason
about one weapon and one target at a time, squad tactics were mostly
"smoke and mirrors", and search cost grows with the action set. Hard to
give personality, since the planner seeks the cheapest plan, not the
in-character one.

**HTN planning** (Killzone, Horizon Zero Dawn). Designers write how a
task breaks into subtasks; the planner picks among the methods whose
conditions hold. Cheaper and more controllable than GOAP, since it only
searches the decompositions authors wrote. Horizon combined "HTN planning
and utility based decision making" and coordinated groups of agents
([Guerrilla](https://www.guerrilla-games.com/read/the-ai-of-horizon-zero-dawn)).

**Utility AI** (Dave Mark's Infinite Axis Utility System, used in Guild
Wars 2: Heart of Thorns; Kevin Dill's dual utility). Each option is scored
from considerations, each a curve over one input; the best scores wins.
"Entirely data-driven", and the AI "rarely—if ever—get's 'stuck' in a
behavior" ([gameai.com](https://gameai.com/iaus.php)). Dill's dual utility
adds a priority band before the score, so emergencies always beat chores.
Weakness: many numbers to tune, and behaviour is less obvious to read than
a tree unless the scores are shown.

**Advertised acts** (The Sims). Objects carry behaviours that advertise
"what need(s) of a Sim it will satisfy"; a Sim picks "the behavior that
maximizes their current happiness", with personality scaling each motive.
New objects bring their own behaviour with no change to the Sims; the
warned cost is balance ("collections of objects that are balanced" are
hard) ([Programming Objects in The Sims](https://qrg.northwestern.edu/papers/Files/Programming_Objects_in_The_Sims.pdf)).

**Social practices** (Versu, Richard Evans). Practices (a meal, a
greeting, a card game) give roles and offer actions; "The practices never
control the agents directly; they merely provide suggestions", and "It is
always the individual agent who decides what to do, using utility-based
reactive action selection". Practices give coordination and continuity;
agents decide. Written without assuming who plays which role, so the same
scene plays out differently with a different cast. Cost: "a difficult and
time-consuming tuning problem" ([Evans and Short, 2014](https://www.cs.uky.edu/~sgware/reading/papers/evans2014versu.pdf)).

**Roguelikes and sims.** CDDA's NPC AI is hand-written C++ per situation;
its developers called it "extremely basic" and players' complaints are
thin, odd NPCs ("NPCs pick up every rock") ([CDDA forum](https://discourse.cataclysmdda.org/t/some-ideas-for-the-structure-of-an-npc-overhaul/5087)).
RimWorld runs a think tree (a behaviour tree) over job givers, with work
priorities and reservations. Caves of Qud gives creatures a Brain with a
goal stack and builds history by "the subjective contextualization" of
likes and hates, not an objective clockwork
([SE Daily](https://softwareengineeringdaily.com/wp-content/uploads/2025/01/SED1801-Caves-of-Qud.txt)).
Dwarf Fortress drives dwarves from personality facets, values and needs
(general knowledge), and its stories come from that, at a CPU cost.
S.T.A.L.K.E.R. ran a cheaper detail level off screen (note 21).

**What we take from this.** Shipped games that want personality and
growth settle on scoring (utility) for the choice, something that offers
the options (objects, practices, jobs), and authored decompositions (HTN)
for long tasks. Trees and state machines stay for small, fixed behaviours,
which is what our creatures are.

## 3. Our proposal: offers, scores and plans

The mind chooses by scoring what is on offer, not by walking a tree.

```text
signals ──► considerations ──► score each offer ──► best offer ──► can/submit
(traits,     (integer curves     (priority band,       (trace kept)
 state,       from data)          then score)
 beliefs,
 goals)        offers come from: goals, places, items, beings,
                                 practices (a fight, a meal, a job,
                                 a drama role), orders, reflexes
```

1. **Signals.** Everything the mind can weigh is a named integer signal:
   traits (engine list plus universe additions), state (fear, anger,
   hunger, pools), beliefs about the scene (a hostile seen, my odds,
   distance to cover), goals and orders, and later relationships ("trust
   in Mara"). A universe adding a trait adds a signal; nothing else needs
   editing.
2. **Offers.** Candidate acts come from what is around and what the agent
   wants, as in The Sims and Versu: a hostile offers `attack`, cover offers
   `move` and taking cover, a door offers `open`, a squad leader's order
   offers its act, a fight offers flee and surrender, a drama role offers
   its next beat. Offers are data records attached to things, places and
   practices, so new content brings its own behaviour.
3. **Considerations.** Each offer lists considerations: one signal through
   an integer curve (a short table of points, per-mille out), times a
   weight. Traits enter here: bravery raises `attack`'s score and lowers
   `flee`'s.
4. **Score.** Dill's dual utility: each offer has a priority band
   (reflex, emergency, order, need, goal, idle). The highest band with any
   offer wins; inside it, score = base + the sum of weighted
   considerations, all integers. Ties go to a fixed order, so the same
   state always gives the same choice, with no dice.
5. **Plans** for long goals (Sprint 9 and on): HTN-style methods as data,
   a task with conditions and ordered subtasks ("get food": go to the
   cache, take, eat; or hunt; or beg). Utility picks which method when
   several hold. A plan is cached and reused while it stays valid, so
   most turns cost nothing.
6. **Thinking modes as budget.** Fast: keep the current plan or last
   offer while it holds (habit, no cost). Slow: score offers and
   replan, each offer scored or method tried costing budget steps. Slow
   thinking spends Focus (the Sprint 3 trial). Reflection (Sprint 9): after
   big events, re-rank goals and update beliefs.
7. **Detail levels.** A background agent scores only the offers of its
   top goal and a few reflexes; a named agent scores everything in sight;
   a Cast member plans. Off stage, a drama runs the same goals with
   coarse offers (travel to a town, bargain with a rival) at its own time
   step, on its own thread, never blocking the bubble.
8. **Your domains stay,** as the context that filters offers rather than
   a hand-wired state machine: in combat, combat offers and reflexes are
   scored; at rest, rest and social ones. A domain changes when the top
   band's winner belongs to another domain, so no transitions are wired.
9. **Explaining.** The trace is the score sheet: every offer considered,
   each consideration's input and output, the band and the winner. That
   answers "why did it do that" directly.
10. **Later parts plug in:** relationships and memories are new signals;
    dialogue acts are offers from a conversation practice; the VM is a
    consideration that runs a program to produce a score (so evolution
    tunes scoring without taking the decision away from the trace); Lua
    hooks can add offers.

**Creatures** keep their hard-coded behaviours, as accepted ("minds are
much simpiler with hard coded behaviors"). Raising one to an agent swaps
in this mind.

**Sprint 3 builds** only what the fight needs: signals, offers from
beings and cover, considerations, dual-utility scoring, fast and slow
modes with the Focus trial, traces, and the combat, survival, rest and
travel domains as filters. Plans, practices and relationships come in
Sprint 9.

## 4. The main alternative

**Your state machine plus decision trees**, written as data. Better: easy
to read and predict, little tuning, enough for Sprint 3's fights.
Worse: traits enter only where an author put a branch for them, every new
trait, need or universe item means editing trees, trees grow fast with
inputs, and long goals and dramas need another system on top. We'd expect
to replace it by Sprint 9.

Rejected: **GOAP** (search cost grows with the action set; it finds the
cheapest plan, not the in-character one) and **behaviour trees** as the
main chooser (same limits as decision trees).

## 5. Costs and risks

- **Tuning.** Utility needs numbers; Versu and The Sims both report it.
  Mitigation: a few considerations per offer, universe defaults, and the
  score sheet in the agent inspector so a wrong choice shows its cause.
- **Predictability.** Less obvious than a tree until you read the score
  sheet; tests check behaviour statistically (bravery, altruism).
- **Cost per turn.** Scoring is linear in offers times considerations;
  budgets cap offers per tier, and fast mode skips scoring.

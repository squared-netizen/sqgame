# 32. Acts that cross scales

Status: draft, waiting for Jesse. Placed as its own note by Jesse
(2026-12-25, "Its own note 32", question C3c of
[../plans/computers.md](../plans/computers.md)).

How an act done in one level of the simulation reaches another: a missile
from a site outside the bubble that lands in it, or a nuclear charge, a
theft or a purchase in or from the bubble that changes a city, a faction
or a market outside it. Notes 28 (scaling and reducing) and 31 (dramas)
say how levels and dramas run; this note says how an act moves between
them.

## 1. Jesse's vision

> as 1 but actions taken that effect the rest of the sim get added to the
> catchup or drama material. So launching a missile at an enemy in the
> local bubble actually fires the missile. It appear in the reality bubble
> and now there is one less missile at the point outside the bubble.
>
> Some event like the missile launch are dramatic and serious enough to
> warrant more sim time, but its off screen so it can go into some
> background work. [...] for the most part i see only bying a book of the
> Net or a map, or blueprints or formulas, gear, etc. Thibgs that dont
> need a lot of detail. But what if the pc detonates a nuclear mining
> charge in a crowded city? that has to illicit a equally dramatic
> response. What if the pc hacks into the orbital defense platforms an
> fires on a monster on the surface? or steals Classified research data.
> These things should be possible but should also be able to cross
> scales. (2026-12-25, 9:44 AM)

Also his, from notes 28 and 31: the bubble "should NEVER wait on a
background system"; dramas are "off stage", run "at computer speed" on
the game clock, may lag but never lead it, and catch up when the bubble
reaches them; dramas are only among elites.

## 2. What exists

- **Dwarf Fortress** (Sprint 9's reference): world events off screen are
  history entries with causes; the player's acts at home write the same
  entries and change civilisations' attitudes, which reach the fort as
  migrants, sieges and diplomats (general knowledge).
- **RimWorld's storyteller**: a weighted budget of threat by colony
  wealth; large acts raise later events (general knowledge).
- **Stellaris and Paradox games**: acts are modifiers on scaled
  populations (opinion, stability), not simulated people (general
  knowledge).
- **CDDA**: no scales above the map; a nuke on the map is a field and
  terrain change only, with no faction response beyond its fixed
  opinion values. This is the gap Jesse names.

## 3. Responsibilities

- Carry acts in both directions at the turn boundary: down (a scaled
  level's act lands in the bubble) and up (the bubble's act lands in a
  scaled level).
- Give every such act an integer weight and route it: deltas only, or
  deltas plus a response.
- Start or feed responses: elites through dramas (31), everyone else
  through the scaled level's catch-up rules and counts (28).
- Make new elites from serious and severe acts (Jesse, 2026-12-25), so
  the world does not start with every possible elite.
- Write a history event (22) for each act above trivial, with its cause.

It must never: make the bubble wait for a response; let a level record and
the bubble disagree after a handover; simulate detail outside the bubble
(28).

## 4. Data

```text
CrossAct     id, kind, source (place, level, entity), target (place,
             level, entity or area), turn, weight, payload (counts and
             stocks moved, or an entity record to reduce into the bubble)
ActKind      universe data: weight from size (a function of payload
             counts, integer), threshold bands, which level stocks and
             counts it changes, which response templates it may start
Response     a drama start or feed (31), or a catch-up rule change on a
             level record (28), each with a delay in turns
```

A CrossAct is under a hundred bytes; only acts above trivial are kept as
history events.

## 5. Inputs and outputs

- Reads: level records (28), elites and their ties (31), history (22).
- Gives: `cross_down(act)` (reduce the payload into the bubble when it
  arrives, debit its source), `cross_up(act)` (write deltas, route the
  response), `weight(act)`.
- Writes: only at the turn boundary handover (6, 31).

## 6. Equivalence classes and transitions

Weight bands (names are ours, values universe data):

1. **Trivial:** a purchase over the Net, a map or formula bought. Level
   deltas only, no history event.
2. **Small:** a death, a theft of goods. Deltas and a history event.
3. **Serious:** stolen classified research, a hacked defence platform
   firing. Deltas, a history event, and a response started on the
   Social or Aggregate thread.
4. **Severe:** a nuclear charge in a crowded city. As serious, plus the
   elites it touches start dramas, and the response is surfaced as news
   across the levels it reached.

Transitions: an act is weighed when it happens, routed at the next turn
boundary, and its response lands at a later boundary.

## 7. Boundaries

- **28 Scaling and reducing:** owns level records and catch-up; this note
  writes deltas to them and changes their rules for a while.
- **31 Cast and dramas:** owns dramas; this note starts or feeds them for
  the elites an act touches.
- **22 History:** records the acts.
- **6 Turns:** the handover happens at turn boundaries.
- **Computers plan:** a remote command through a scaled network is one
  source of acts.

## 8. How the editor controls it

Act kinds, weights and response templates are universe data, edited as
forms. The debug console can fire an act at a level and show its route.

## 9. Tests that prove it

- A missile from a scaled site: the site's stock drops by one and the
  missile appears in the bubble at the same handover.
- Conservation: every down or up act leaves totals equal across the
  levels it touched.
- The bubble never waits: a severe act's response runs on its thread and
  lands only at a boundary.
- Bands: each band's act produces exactly its band's outputs.

## 10. Proposal

As above: two directions at the handover, an integer weight per act, four
bands, elites respond through dramas and everyone else through catch-up.

## 11. Open questions

1. Settled 2026-12-25, 9:47 AM, his words: "Powerful events can generate
   elites. We dont need every possible elite added and simulated at
   start. They can be generated from some in game events." So the
   elites-only reading stands, and a serious or severe act can also make
   new elites: the agent who leads the response, a survivor with a
   grudge, the person whose research was stolen. A new elite joins the
   Cast (note 31) and may start a drama. This widens note 31's ways to
   become an elite (until now, a recognized opponent of an elite); which
   acts make elites is the act kind's data.

## 12. End goal and extension options

Needed: the two directions, weights, bands, routing, history events.
Extension: chains (a response that is itself an act), reputation by
level, acts between two scaled levels with no bubble involved.

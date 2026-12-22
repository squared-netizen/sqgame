# 24. The relationship graph

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 24 in the plan's Sprint 1.

How each agent sees each other agent: a directed graph with several
dimensions on each edge, changed only by evidence and traceable to it. It
is also the graph dramas build around a Cast member (31).

## 1. Jesse's vision

His agent notes: A's view of B separate from B's view of A; dimensions
such as liking, trust, attraction, fear, respect, resentment; changed by
evidence, never by fixed points. Personality includes the relationship
graph (2026-12-20). On the weighted graph: "i had a directed weighted
graph idea. but lost my notes." and "the weights where a set i think"
(2026-12-18). Dramas start "by generating a graph with weights that is
centered on a given cast member" (2026-12-20).

## 2. What exists

**CDDA:** NPC opinions of the player only (trust, fear, value, anger).
**Dwarf Fortress** (general knowledge): relationships of many kinds
(friend, grudge, lover, kin) formed from shared events. **Crusader Kings**
(general knowledge): opinions as sums of named, dated modifiers, which
players read as reasons ("+20 grateful for gift, decays in 5 years"); the
best-known way to show the evidence behind a number.

## 3. Responsibilities

Directed edges with a set of weights (Jesse's "set"), kin and roles
(family, employer, faction) as typed edges, evidence-based updates with
each change citing an event (22) or a belief (23), decay over time, and
queries: the neighbourhood of an agent weighted by closeness (what a drama
needs).

It must never change an edge without a cited reason, or assume symmetry.

## 4. Data

```text
Edge      from, to, weights {liking, trust, attraction, fear, respect,
          resentment}, roles (kin, employer, ...), last evidence ids
Change    edge, dimension, delta, reason (event or belief id), turn
```

Weights are small integers (for example -1000 to 1000), not the floats of
the agent notes' sketch, per Jesse's integer rule of 2026-12-22.

Edges exist only between agents who have met or are linked by role; a
background agent keeps a few, a Cast member many (21's tiers).

## 5. Inputs and outputs

Takes interpreted evidence from the agent model (21) after events; gives
edges, neighbourhoods and the change log to 21, 26, 31 and the inspector.

## 6. Equivalence classes and transitions

Per dimension, bands (hostile to devoted for liking; and so on). Edge
state: unknown, acquainted, close, estranged. Transitions only by cited
changes and decay.

## 7. Boundaries

21 interprets evidence; 22 and 23 supply it; 31 reads neighbourhoods; 28
folds ties of counted agents into faction relations.

## 8. How the editor controls it

Campaigns set starting edges; the relationship view shows an edge's
weights and its change log (Crusader Kings style reasons).

## 9. Tests that prove it

A's change to B leaves B's view of A alone; every change has a reason; in
Jesse's missing-supplies scenario, Elias's trust in Mara falls only after
he comes to believe she took them (Sprint 9's done-when).

## 10. Proposal

Directed edges with a set of weights per edge, as Jesse leaned to, each
change logged with its reason, shown as reasons in the UI.

## 11. Open questions

His notes' questions on romance, attraction, friendship, loyalty and
trust stay with Sprint 9's experiments, as the plan says.

## 12. End goal and extension options

Needed as above. Extension: universes add dimensions and role kinds.

## Sources

- Jesse's agent notes, section 11.
- CDDA opinions, Dwarf Fortress and Crusader Kings: general knowledge.

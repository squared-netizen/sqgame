# 22. World history

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 22 in the plan's Sprint 1.

What happened, recorded as events with stable ids and causes, from the
history generated before play to what play and dramas add, with rules for
keeping it within the phone's budget.

## 1. Jesse's vision

His agent notes: a world-history graph of what happened, kept apart from
what each agent knows; events with stable ids and causes; Dwarf Fortress
as the reference. The plan's note on Sprint 9: "use Dwarf fortress as
inspiration". Dramas' results reach the world at turn boundaries (31),
and detective play uncovers them (2026-12-20).

## 2. What exists

**Dwarf Fortress** (general knowledge, and the world activities page):
world generation runs centuries of history (wars, sites, figures,
artifacts) browsable in Legends mode; play keeps adding to it; the legends
are a favourite of players and the source of many retold stories; large
histories cost load time and disk.

**Story sifting** (Kreminski and Ryan): sifters query an event log for
narrative patterns; their first lesson for authors is to record causality,
which most simulations do not; tag events several ways; choose the grain
with care.

## 3. Responsibilities

Events with stable ids, time, place, kind, actors, participants, causes
and a small payload; queries (by actor, place, time, cause chain);
retention: what is kept in full, summarised or dropped, by importance and
age; generated prehistory for a campaign.

It must never hold an agent's belief (23 does) or a relationship score
(24 does).

## 4. Data

```text
Event     id (64-bit), turn, place (world point), kind, actor,
          participants, causes (event ids), tags, payload, importance
Summary   replaces many old low-importance events with one ("traded
          with the camp 40 times in spring")
```

## 5. Inputs and outputs

Takes events from 16, 31, 28, 12; gives queries to 23 (what could be
witnessed), 24 (evidence), 19 (the history browser), 31 (sifting).

## 6. Equivalence classes and transitions

Event retention: full, summarised, dropped. Importance bands: trivial,
local, notable, historic. Transitions by age and importance; Cast members'
events and anything a quest refers to are never dropped.

## 7. Boundaries

23 memories refer to events by id; 24 updates cite events as evidence; 31
writes through the handover; 15 saves it.

## 8. How the editor controls it

The history browser in the debug console; campaigns author prehistory as
events.

## 9. Tests that prove it

Every event's causes exist (or were summarised, leaving a summary id);
retention keeps the store under its budget over a long run; protected
events are never dropped; queries return events in time order.

## 10. Proposal

Jesse's event schema with causes and tags, importance-based retention
with summaries, Dwarf Fortress-style prehistory for campaigns.

## 11. Open questions

1. Settled 2026-12-22. Asked how much history a campaign generates
   before play (authored only, back to the landing, or centuries), Jesse
   answered: "The author decided, for the first universe and campaign it
   will be back to the founding." So history depth is each universe
   author's choice, and the first universe and campaign go back to the
   colony's founding. Asked whether the decades from the founding to the
   start of play are generated or authored, he answered "Generated". So
   the author writes history up to the founding, and the years from the
   founding to the start of play are generated.

## 12. End goal and extension options

Needed as above. Extension: a chronicle screen built from sifting
patterns; legends export for sharing.

## Sources

- Jesse's agent notes, section 10 (`docs/research/agent-architecture-notes.md`).
- [Kreminski et al., Authoring for Story Sifters](https://mkremins.github.io/publications/AuthoringSifters_TAP.pdf).
- [Dwarf Fortress wiki: world activities](https://dwarffortresswiki.org/index.php/World_activities).

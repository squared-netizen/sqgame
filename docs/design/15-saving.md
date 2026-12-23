# 15. Saving and loading

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 15 in the plan's Sprint 1.

What a save holds and how it is written and read: the world as play left
it, within the disk cap, readable across versions.

## 1. Jesse's vision

A save records the universe and campaign it was made with (the plan). Disk
use is capped at 20 GB to start, as a setting (question 4). Replay is not
a goal (2026-12-20), so a save is the state, not a log of inputs.

## 2. What exists

**CDDA** (about 8,100 lines): JSON files per overmap, per submap segment
(saved in groups of 32), per character; compressed in newer versions.
Players complain about save size in long games and slow saves on phones.

**GridWorld:** one text format for maps and saves: cells that differ from
their kind, and every entity with its components; a registry gives each
component one function for both directions; ids renumbered on load;
missing fields keep defaults; unknown names are errors.

## 3. Responsibilities

Save and load: the clock and queues (6), level records and lasting
differences (28), stored chunks (3, 5), entities and summaries (7),
history, memories and relationships (22 to 24), dramas (31), the save's
own content (designs, generated records). Version and migration checks.
Autosave at safe points (a turn boundary).

It must never save mid-turn, or write a save that names no universe and
campaign version.

## 4. Data

GridWorld's approach, in a binary form for speed with a text form for
debugging: each component has one serialise function used in both
directions; chunks compressed (28); the save holds region files plus a
header naming the universe, campaign, versions and the turn. Updated
2026-12-22: the save is one packed `.sq`, written through squared's
sqdrive, which journals each save to a temporary file and packs it at an
opportunity (Jesse: "Saves get wrote to a temp file and packed at
opportunity"; `docs/specs/save-format.md`).

## 5. Inputs and outputs

Gives `save(slot)`, `load(slot)`, `autosave()`; each system registers its
own parts.

## 6. Equivalence classes and transitions

Save state: writing, complete, corrupt (detected by checksum), outdated
(older version, migratable or not).

## 7. Boundaries

Every system with state registers with this one; 1 names versions; 6
gives the safe point.

## 8. How the editor controls it

The editor opens a save as a read-only world for inspection and can export
its text form.

## 9. Tests that prove it

Save then load gives the same state for every registered part (equality,
not replay); a truncated file is detected; an older version migrates or is
refused with a reason; save time and size measured on the phone.

## 10. Proposal

GridWorld's one-function-per-component registry, binary with a text
debug form, region files, written at turn boundaries.

## 11. Open questions

None for Jesse yet; the format is measured in Sprint 2.

## 12. End goal and extension options

Needed as above. Extension: cloud or shared saves later.

## Sources

- GridWorld README in this repo; CDDA save layout from the earlier
  research and general knowledge.

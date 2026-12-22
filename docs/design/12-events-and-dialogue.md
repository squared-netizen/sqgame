# 12. Authored events, conditions and dialogue

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 12 in the plan's Sprint 1.

What campaign authors write by hand: triggers, conditions and effects
(CDDA's effect-on-conditions), quests, and authored dialogue trees. The
procedural side of talk is entry 26; the emergent side of story is 31.

## 1. Jesse's vision

A campaign holds authored content and specially chosen seeds, unique
characters and possibly seeded quests (question 6). Mechanics: the
engine's event and condition data, CDDA's EOCs as the reference, edited in
the Code editor with completion and checks (the plan's Should). Dynamic
quests are still to come in his notes (2026-12-18).

## 2. What exists

**CDDA's effect-on-conditions** (`doc/JSON/EFFECT_ON_CONDITION.md`, 6,179
lines, read 2026-12-22): an object with a condition and effects, run on
activation, on a schedule (`recurrence`), on a game event, or on death;
"alpha and beta talkers" for who is checked and affected. Its own docs
admit a legacy quirk ("`npc_has_effect` ... check the player ... won't be
fixed, since dialogues still use it"). It grew from NPC dialogue into a
small language in JSON, with variables and math, and its documentation is
now the longest in the project, which is the warning: a data format that
keeps gaining logic turns into a programming language without a
programmer's tools.

**GridWorld triggers:** link triggers move an entity at once; exit and
named triggers become events drained each turn; triggers fire on enter,
leave or use, never on arrival, so links cannot loop.

**RPG Maker and EasyRPG:** event pages with conditions and command lists,
edited in a form editor; loved by authors for being visual.

## 3. Responsibilities

Triggers (on enter, leave, use, touch, notice, time, game event, death;
those on tiles are placed through the tile map's trigger layer, 3, which
also carries traps and links between maps), conditions
(a fixed vocabulary of checks), effects (a fixed vocabulary of acts
through owning systems), quests (goals, stages, rewards), authored
dialogue trees with conditions and effects, and campaign variables.

It must never bypass owning systems (an effect that spawns calls system
7), or run arbitrary code.

## 4. Data

```text
Event     id, trigger, condition, effects, false effects, repeat rules
Condition a tree of checks from a fixed list (skill check outcome in a
          band, has item, skill at least,
          relationship at least, time between, variable equals, ...)
Effect    a list of acts from a fixed list (spawn, give, set variable,
          start quest stage, start drama, say line, move, ...)
Quest     id, stages, conditions to advance, rewards
Dialogue  nodes: line (or a dialogue act for 26), responses with
          conditions and effects
```

## 5. Inputs and outputs

Reads game events (16), world state through queries; writes through
owning systems; gives the editor the list of every check and effect with
its fields for completion.

## 6. Equivalence classes and transitions

Event state: armed, fired, spent (one-shot), disarmed. Quest stage:
unknown, offered, active, stage n, done, failed.

## 7. Boundaries

16 sends game events; 26 turns authored lines into acts where the campaign
wants procedural speech; 31 may start or be started by events; 22 records
fired events that matter.

## 8. How the editor controls it

Events, quests and dialogue edited as forms (RPG Maker's way) and as JSON
in the Code editor with completion from the check and effect lists; the
debug console fires any event and shows why one did not.

## 9. Tests that prove it

Every check and effect has a table test; an event fires once when
one-shot; triggers never fire on arrival (GridWorld's rule); a broken
reference in a campaign fails at load with file and line.

## 10. Proposal

A fixed vocabulary of checks and effects in JSON, kept small and
documented from one schema, with no variables-and-math growth; anything
needing logic beyond it is engine code or a later Lua hook (the plan's
extension option), not more JSON.

## 11. Open questions

1. Settled 2026-12-22, his words: "I think a fixed list for as many
   trigger types as reasonable, maybe the most common for speed and ease.
   But this is maybe where those later lua hook go." Causes, checks and
   effects are fixed engine lists in JSON, covering the common cases fast;
   what the lists can't cover is where the later engine-side Lua hooks go.
   Records stay JSON ("JSON only", note 1); no expressions or loops in
   JSON.

## 12. End goal and extension options

Needed as above. Extension: dynamic quests generated from dramas (31) and
history (22) when Jesse's notes on them arrive.

## Sources

- CDDA `doc/JSON/EFFECT_ON_CONDITION.md`, read 2026-12-22.
- GridWorld README in this repo.

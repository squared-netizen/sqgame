# 19. The debug console, test play and decision traces

Status: accepted 2026-12-22 (group acceptance, see README). Review entry 19 in the plan's Sprint 1.

Complete control over a running game from sqIDE and a simple console in
the player, plus the inspectors and traces that explain why things
happened.

## 1. Jesse's vision

A debug console reachable from sqIDE with complete control (spawn,
teleport, edit any entity, change time, reveal the map), its commands in
sqIDE's Commands search (the plan's Must). "The player needs a simple
in-game debug console. Use libgdx's third-party console as inspiration"
(Sprint 4 note).

## 2. What exists

**CDDA's debug menu** (about 18,200 lines with test play): spawning,
teleporting, editing, map reveal, a map editor. **Aurora 4X's SpaceMaster
mode** (earlier research): edit anything in the running game. **libGDX
in-game console** (StrongJoshua): commands you define run from inside the
game, with live logging shown in the console. **GridWorld's inspector:**
screens for the map with fog, tile detail, tile kinds, entities,
components and vision from any tile.

## 3. Responsibilities

Commands registered by each system (spawn, set, teleport, time, reveal,
fire event, step drama, force handover, and so on), one registry used by
the player's console and sqIDE's Commands search; inspectors (GridWorld's,
grown: entity, Mind, relationships, history, dramas, level records);
decision traces from 21 and 25.

It must never be reachable in a shipped campaign that turns it off.

## 4. Data

Command (name, arguments with types for completion, system), trace
(agent, inputs, candidates, scores, choice).

## 5. Inputs and outputs

Takes commands from the console or sqIDE; calls owning systems; shows
inspector views and traces.

## 6. Equivalence classes and transitions

Console state: closed, open, running a command. Build: debug (full
console), player (simple console, campaign may disable).

## 7. Boundaries

Every system registers its commands and inspector pages here.

## 8. How the editor controls it

It is the editor's control channel to the running engine (Sprint 5).

## 9. Tests that prove it

Every registered command has a test that runs it; sqIDE sees the same list
as the player's console; a disabled console cannot be opened.

## 10. Proposal

One command registry fed by every system, the libGDX console's simple
shape in the player, GridWorld's inspector grown into the debug build's
inspectors.

## 11. Open questions

None for Jesse.

## 12. End goal and extension options

Needed as above. Extension: universes add commands for their own data.

## Sources

- [libGDX in-game console (StrongJoshua)](https://gh.r-mj.com/StrongJoshua/libgdx-inGameConsole).
- Earlier research in this repo (`docs/research/editor-player.md` 5.3).
- GridWorld README in this repo.

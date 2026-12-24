# Death, the death screen and succession

Version 1. Status: draft 2026-12-24. The death screen belongs to Sprint 4
(the game loop); succession waits for Sprint 9 (agents, history and
relationships), whose ties decide who a successor can be, and its questions
are asked then (Jesse, 2026-12-24: "Successor in Sprint 9"). Research: [../research/death-and-succession.md](../research/death-and-succession.md).
Parts marked "ours" are our proposals; "open" parts wait for his answer.

## 0. Jesse's words

- "Display game stats, world data. give the player a change to export
  their play stats. Play on as a successor." (2026-12-24)
- "Only as successor or with powers." (2026-12-22, switching the player
  character)

## 1. When the player character dies

- The model notes the death (it does now: "You die.") and stops taking
  the player's acts (ours). Play stops at once: no turn passes until the
  successor is chosen (ours).
- The play screen gives way to the death screen (section 2). Today it
  stays on the play screen and nothing says what happened; that is the
  first thing built (ours).
- The world is kept: the save is not deleted (Jesse: "Play on as a
  successor").

## 2. The death screen

What it shows (Jesse: "game stats, world data"):

- **The life (ours):** name, species, age, days lived (from the world
  start or birth), cause of death (the last damage event's source and
  type), where (place name and cell), the final day and time.
- **Stats (ours):** kills by species, damage dealt and taken, the longest
  fight, distance walked, skills gained, items made, the last 20 log
  lines.
- **World data (ours, built 2026-12-24):** the campaign's title and the
  date, the beings alive in the world, and the cells the player character
  remembered. Jesse can widen it (more in Sprint 9: factions, the Cast).
- **Export (Jesse: "a chance to export their play stats"):** a button
  that writes the whole record as text, the morgue file, to the folder the
  player picks, as the crash log's export does (decision 46). File name
  `<name>-day<N>.txt` (ours).
- Then **Title** (back to the menu, the save kept). **Continue as a
  successor** (section 3) joins it in Sprint 9.

## 3. Succession (open, Sprint 9)

1. Who the successor is (open, question 1).
2. What the successor inherits: items, property, relations, quests, the
   map's memory (open, question 2).
3. What "world data" covers on the death screen: ours for now (section 2).
4. Whether a player can load an earlier save after a death, or the death
   stands (open, question 4).

## 4. Built (2026-12-24)

- `LifeStats` (session.cppm), tallied from the event log as it is read
  and saved as `entities/life.bin` beside the store (a save without it
  counts from its load).
- The model's `#death` info rows and `life_record()`; the death pane
  (`DeathPane`, `DeathView`): the record as selectable text, Export stats
  (a folder picker, then `sqgame-<campaign>-day<N>.txt` with the last
  log lines) and Title.

## 5. Build order (ours)

1. The death screen with the life, stats and export, and Title: play
   stops cleanly and says what happened.
2. Succession in Sprint 9, once sections 3.1 and 3.2 are settled. Until
   then the death screen offers Title only.

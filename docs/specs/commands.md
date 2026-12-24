# Command registry and the player's console

Version 1. Status: accepted 2026-12-23 (Jesse, "Accept console"),
including the parts marked ours. Design note 19; squared's
`sq.console` (`docs/programmer/console.md` in squared). Parts marked
"ours" are our proposals. Research:
[../research/sprint4-console-touch.md](../research/sprint4-console-touch.md),
section 1.

One list of commands that every system adds to, run from the player's
simple console, from the debug build's console, and later from sqIDE's
Commands search (Sprint 5).

## 0. Jesse's words

- "The player needs a simple in-game debug console. Use libgdx's
  third-party console as inspiration. its one github." (Sprint 4 note)
- The plan's Must: a debug console reachable from sqIDE with complete
  control (spawn, teleport, edit any entity, change time, reveal the map),
  its commands in sqIDE's Commands search.

## 1. What we take from where

- **squared already has the console:** `sq.console`'s `Console` holds the
  scrollback, the input line with history and Tab completion, the command
  table (`add( name, help, handler )`) and quote-aware words (`Args`:
  `say "two words"`); it allocates nothing and draws separately. sqgame
  builds on it rather than writing another (ours).
- **From the libGDX console** (StrongJoshua's): commands as plain
  functions with help text; one interface with a drawn and a headless
  side, so tests run every command; hidden commands that still run.
- **Its users' complaints, avoided** (ours): several systems add commands,
  not one class (its issue 55); errors name what was expected, not "Bad
  parameters" (PR 50); opening and closing are hooks the game uses (issue
  56); lines from other threads don't crash it (issues 38 and 60); it
  completes arguments, not only names.

## 2. A command

| Field | Holds |
| --- | --- |
| name | lower case, words joined by `_` (`spawn`, `time_set`) |
| system | the owning system's note number (`7` entities) |
| help | one line |
| arguments | a list, each with a name, a type and whether it may be left out |
| build | debug only (Jesse, 2026-12-23: release strips all debug code) |
| handler | runs on the model's thread at a turn boundary |

**Argument types**, all whole numbers or names (ours, from Jesse's
integers rule; no real numbers):

| Type | Typed as | Completes |
| --- | --- | --- |
| `int` | `42`, `-3`, `0x2a` | |
| `text` | a word, or several in double quotes | |
| `id:<kind>` | a record id (`id:species` → `human`) | ids of that kind from the loaded catalog |
| `cell` | `x y z`, or `here`, or `there` (the last cell tapped) | `here`, `there` |
| `being` | a world id, `me`, or `target` (the one being chosen) | `me`, `target` |
| `choice` | one of a fixed list | the list |

- Tab completes the command's name, then each argument in turn (ours).
- A wrong argument is refused with the command's form and the word that
  failed: `spawn <id:species> [count:int]: "gobln" is not a species`
  (ours).

## 3. Where commands run

- **Typed on the UI thread, run on the model's.** The console sends the
  line as a telegram; the model parses it, runs it at the next boundary
  (note 15: never mid-turn), and sends lines back. The UI never touches
  the model (ours).
- **Lines from any thread** (the save packer, later the drama thread) go
  through squared's Telegraph to the console, never straight into its
  scrollback (ours, libGDX issues 38 and 60).
- **Opening the console** stops an activity of the player character, as a
  tap does (player-app.md, section 5); **closing it** changes nothing
  else (ours, libGDX issue 56).

## 4. Which builds have it

Jesse, 2026-12-23: "A release build of the player strips out all the
debug code." and "A debug build includes the console". So:

- **The debug build of the player** (on Jesse's phone, and sqIDE's test
  play) has the console with every command in section 5. That is the
  "simple in-game debug console" of his Sprint 4 note (our reading).
- **The release build has no console**: the registry, the console and
  every command are compiled out, not hidden (squared's `CONSOLE=0`
  links none of it).
- **Opened** with a three-finger tap or the `` ` `` key (squared's own
  gestures).
- What players of a release build need from the console's old list
  (saving, the game date, crash logs) lives in the pause menu and
  Settings instead ([player-app.md](player-app.md)).

## 5. The debug build's commands, Sprint 4

Complete control starts with these (ours; more come with each system),
with squared's built-ins (`help`, `clear`, `close`, `copy`) and `save`,
`stats` (RAM, frame time, turn time) and `time`:

| Command | Arguments | Does |
| --- | --- | --- |
| `spawn` | `id:species`, `count:int`, `cell` | makes beings |
| `give` | `id:item`, `count:int`, `being` | puts items in a being's pockets or at its feet |
| `teleport` | `cell`, `being` | moves a being |
| `kill`, `heal` | `being` | |
| `set` | `being`, `choice` (attribute or pool), `int` | sets a value |
| `time_set`, `time_step` | `int` turns | the clock |
| `reveal` | `int` radius | adds cells to the player character's memory |
| `fov` | `being` | shows that being's field of view |
| `inspect` | `being` or `cell` | every component, as text |
| `mind` | `being` | the last decision traces (behaviour.md) |
| `god` | | the player character takes no damage |

Sprint 5 adds (test-play.md, section 6; editor-link.md, section 4):

| Command | Arguments | Does |
| --- | --- | --- |
| `walk_through` | | the player character walks through walls and closed doors; again: it doesn't |
| `reveal` | `int` radius, now optional | with no radius, the whole site the game began in, every storey |
| `commands` | | every command in sq.declare's shape, as JSON (what sqIDE checks the running game against) |

## 6. Sharing the list

- The registry writes itself out as declarations for squared's
  `sq.declare` (each command's name, help and argument types), so sqIDE's
  Commands search lists exactly these while the game runs (Sprint 5, ours).
- A universe adds commands only through engine code for now; commands
  from data are an extension (note 19).

## 7. Tests

- Every registered command has a test that runs it headless and checks
  its effect and its refusal for a bad argument.
- Completion offers each kind's ids from the catalog.
- A command typed mid-activity runs at the next boundary, never mid-turn.
- A release build has no console symbol and opens nothing on a
  three-finger tap or the `` ` `` key; the debug build opens it.
- Ten thousand lines sent from another thread in one second: no line is
  lost past the scrollback's size and nothing crashes.
- The declarations written for sqIDE list the same commands as `help`.

## 8. End goal and extension options

- **Needed:** one registry, a simple player console, the debug build's
  first commands, and the list ready for sqIDE.
- **Extension:** commands in universe data (calling engine verbs), command
  macros and groups (squared's `dump`), a remote console over the bridge
  to Termux (squared's `sqmake console`), inspector screens beside the
  text (GridWorld's), recording a session's commands for a bug report.

## 9. Versions

Version 1. The declaration format sqIDE reads carries the version; a
change to a command's argument types that sqIDE cannot read raises it.

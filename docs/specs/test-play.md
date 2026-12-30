# Test play: Run, Run here and the play window

Version 1. Status: accepted 2026-12-24 (Jesse, "Accept"), including the parts marked ours. Design notes 16
and 19; the plan's Sprint 5. Parts marked "ours" are our proposals.
Research: [../research/sprint5-test-play.md](../research/sprint5-test-play.md).

What Sprint 5 builds on the game's side and in sqIDE's app: how sqIDE
starts the debug engine on what is being edited, and where it shows.

## 0. Jesse's words

- 2026-12-16: "When the run command is used another screen the game
  screen should launch."
- 2026-12-17: "the raw engine in the editor is a debug build and the
  player is optimized for speed."
- 2026-12-18: "what if the engine needs a change that requires a
  recompile? it needs an ide."
- 2026-12-24, asked where the game screen opens: "Play window in sqIDE".
  This replaces the plan's earlier reading of his 2026-12-18 answer (the
  debug engine as a separate app that sqIDE starts): the engine now runs
  inside sqIDE's own app, still in a process of its own (ours: kept from
  the research, so a crash in the game never takes sqIDE down).

## 1. The play window

Godot's Android editor is the model (research, section 2.2).

- **sqIDE's APK gets a second activity, the play window**, declared with
  a process of its own (`android:process=":play"`), a task of its own and
  picture-in-picture allowed. Like sqIDE's own activity it is a
  NativeActivity from squared's shim, so squared's shim gains a second
  class for it (ours; a squared task).
- **Its native code in sqIDE's APK is a small host** (`libsqplay.so`,
  ours) that knows no game: it reads the start file (section 3), loads
  the game's library named there through `sq.plugin`, and hands it the
  activity. The game brings its own squared and libc++, as every plugin
  library does (squared `docs/programmer/plugin.md`).
- **What crosses** (ours): one interface, `squared.play` version 1,
  which the library answers from `query`: a plain struct of C function
  pointers, `on_create(ANativeActivity*, const void* saved, std::size_t
  size)`, and nothing else. From there the game's own squared runs the
  activity as the player app does (player-app.md). Only plain pointers
  and sizes cross, as `sq.plugin` allows.
- **One play window at a time.** Run while a game runs ends that game's
  process first (the bridge's `quit`, then the process is killed after
  two seconds if it is still there; ours), so each Run loads its library
  into a fresh process. A library is never unloaded within a process,
  and never needs to be.
- **Switching:** the play window is its own window. Jesse moves between
  it and sqIDE the way Android moves between windows: recents, split
  screen, or picture-in-picture, where Android gives the play window no
  input (Godot's docs say the same). Back in the play window opens the
  pause menu as it does in the player; Quit to title ends test play and
  returns to sqIDE (ours).
- **The release player is unchanged:** it stays its own app, built
  optimized, for players. Test play never uses it.

## 2. The game's library

- **Built from the same sources** as the debug player (player-app.md,
  section 1), with the console and every debug command, as a plugin
  library instead of an app: `squared.plugin_library{name =
  "sqgame-play", ..., plugin = "sqgame::play::make"}` in build.lua
  (Jesse, 2026-12-21: "Named in build.lua").
- **Two places it comes from** (ours):
  - **The workspace:** when the workspace open in sqIDE is sqgame's own
    repository, Run uses `build/debug/lib/libsqgame-play.so` built
    there (built: `player/build/debug/libsqgame-play.so`, decision 74), and builds it first when a source is newer than the library
    (Jesse: "it needs an ide").
  - **pkg:** otherwise, the `sqgame` package's prebuilt library in the
    prefix (`lib/sqplugin/libsqgame-play.so`), so authoring a campaign
    needs no compiler.
- **Trust:** a library built in Jesse's own workspace is his own code;
  a library from pkg goes through the plugin rules (signed by an accepted
  key once plugin Sprint 7 is built; until then, pkg's own checks).
- **Safe start does not apply:** the library runs in the play window's
  process, not sqIDE's, so its crash ends test play only. sqIDE says so
  and shows the crash log (section 5).

## 3. The start file

sqIDE writes it before every Run, in its own files folder
(`play/start.json`), where the play window's process, the same app, reads
it. JSON (data-format.md), every number a whole number:

| Field | Holds |
| --- | --- |
| `version` | 1 |
| `library` | the absolute path of the game's library (section 2) |
| `cartridges` | the universe's and the campaign's paths, packed or as folders, and any add-ons in order |
| `start` | `"campaign"` for Run; for Run here, a place (section 4) |
| `character` | the campaign's own player character, or an entity id; Run uses the campaign's (ours) |
| `powers` | the test powers to turn on (section 6) |
| `save` | `"none"`: test play starts fresh and never writes a save unless `save` is typed (ours) |
| `bridge` | the port and the secret for the editor link ([editor-link.md](editor-link.md)) |
| `orientation` | optional: `"landscape"` or `"portrait"`, the way up the player's own window is held (its manifest's `android:screenOrientation`); the play window holds the same, either way up, and the game lets it turn upright while the keyboard is up, as the player does. None: any (ours; Jesse, 2026-12-30: the window came up upright; "I type in portrait, because its easier") |
| `assets` | optional: the absolute path of the game's own assets folder (the debug build's `player/build/debug-assets`); the play process's APK is sqIDE's, so the game reads its assets, the dev art among them, from here (decision 83) |

- **Cartridges as folders:** test play reads a campaign straight from the
  workspace's folder, unpacked, so a change needs no pack step (ours;
  cartridges.md already reads both). Built as: the sqgame tool packs the
  workspace's folders before each Run and the start file names the packed
  files, since the engine reads cartridges packed only
  ([sprint5-decisions.md](../plans/sprint5-decisions.md), decision 77).
- **No title screen:** test play starts straight into play, as
  RPG Maker's and EasyRPG's `--hide-title` does (ours).

## 4. Run here's place

Answered 2026-12-24 (Jesse, "Site and cell in the command"). A place is

- a **site and a cell in it**: the site's id from the campaign
  (`compound.test`) and `x y z` from the site's own corner, storey `z`
  as the site counts them; or
- a **site alone**: its own start cell, or its middle when it names
  none.

The command completes site ids from the open campaign. Sprint 6's tile
map editor fills the place from its cursor, so "Run here" there needs no
typing.

## 5. What Run does

1. If the library comes from the workspace and a source is newer, the
   build runs first in sqIDE's Runner (a `run` answer, research
   section 1); a failed build stops Run with the build's errors.
2. The start file is written; a game already running is ended (section 1).
3. The play window starts.
4. sqIDE connects to the game's editor link and shows its state in the
   status line: starting, running, gone ([editor-link.md](editor-link.md)).
5. When the play process ends without Quit, sqIDE says the game stopped
   and offers the crash log, which the game writes to its own folder
   (player-app.md's crash log, kept in the play window's files).

## 6. Test powers

Answered 2026-12-24 (Jesse, "Yes, three start powers"). Test play turns
on no power by itself, and the console's commands stay the powers
(`god`, `teleport`, `reveal`, and the rest of commands.md). `powers` in
the start file, set from the plugin's `powers` setting, lets a Run turn
three on from the first turn:

| Power | Does |
| --- | --- |
| `god` | the player character takes no damage (commands.md's `god`) |
| `reveal` | the whole site the game starts in goes into the player character's memory (commands.md's `reveal`, sized to the site; ours) |
| `walk_through` | a new debug command and power: the player character walks through walls and closed doors, turned on and off by typing it again (ours: a toggle, not RPG Maker's key held, since a phone has no key to hold) |

`walk_through` joins commands.md's debug list with Sprint 5.

## 7. Tests

- A start file with each field missing or wrong is refused with the
  field named, and the play window shows why instead of starting.
- The host loads a test library through `squared.play` and refuses one
  that answers no such interface, with a message.
- Run twice: the first game's process is gone before the second starts.
- A library that crashes on its first turn ends only the play process;
  sqIDE keeps running and offers the log.
- Run here on `compound.test 3 4 1` puts the player character on that
  cell.

## 8. Open questions for Jesse

1. How Run here picks its place before the tile map editor exists
   (section 4). Answered: a site and a cell typed in the command.
2. Whether the game's commands show in Commands all the time or only
   while a game runs ([sqgame-plugin.md](sqgame-plugin.md), section 3). Answered: always listed.
3. Which test powers a start can turn on (section 6). Answered: god, reveal and walk through walls.

## 9. End goal and extension options

- **Needed:** the play window in its own process, the start file, Run and
  Run here, the library from the workspace or pkg.
- **Extension:** hot reload of changed data into the running game
  (the plan's Could; Defold's way, research section 2.3), a battle-test
  start (RPG Maker's), more than one play window, the play window drawn
  in a sqIDE tab later (research, section 4, option C).

## 10. Versions

Version 1. The start file carries its version; a host that reads a newer
one it does not know refuses it by name.

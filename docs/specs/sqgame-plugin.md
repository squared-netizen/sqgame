# The sqgame plugin for sqIDE

Version 1. Status: accepted 2026-12-24 (Jesse, "Accept"), including the parts marked ours. The plan's
Sprint 5 and its task "Write the plugin cartridge (plugin.sqgame) with
its commands and settings section"; squared's extension plan. Parts
marked "ours" are our proposals.
Research: [../research/sprint5-test-play.md](../research/sprint5-test-play.md).

The cartridge that makes sqIDE sqgame's editor: what it declares, what
it names, and how it reaches sqIDE.

## 0. Jesse's words

- 2026-12-16: "the plugin should add a tile map editor screen and some
  extra game specific commands to the code and gui editor. When the run
  command is used another screen the game screen should launch."
- 2026-12-18: "the sqide sqgame plugin, which is different from sqgame
  itself uses the library"; plugins come through pkg ("if it was bundled
  in it would be a different app"); a workspace carries its own plugins
  too.
- 2026-12-21: "Commands only, I pin" (no right-drawer entries);
  "Top-level plugins/"; "Named in build.lua".
- 2026-12-24: "Play window in sqIDE" ([test-play.md](test-play.md)).

## 1. The cartridge

- **Id `plugin.sqgame`**, kind `plugin`, title "sqgame", in this
  repository under `plugin/` (ours), packed by `sqmake plugin` into
  `dist/plugin.sqgame.sq`.
- **Its manifest names** (squared's plugin rules):
  - `program: "sqgame"`: a small host tool built from this repository
    that speaks `sq.tool` (`describe`, `call`), installed by pkg in the
    prefix's `bin/`;
  - `play: "sqgame-play"`: the game's library for the play window
    (test-play.md, section 2), installed by pkg as
    `lib/sqplugin/libsqgame-play.so`. `play` is a new field beside
    `program` and `library` (ours; a squared task), so sqIDE knows the
    plugin runs a game rather than loading a library into itself.
  - Sprint 6 adds `library: "sqtile"` for the tile map editor.
- **How it arrives:** `pkg install sqgame` brings the cartridge, the
  tool and the library; Settings, Plugins imports it. In sqgame's own
  repository the workspace's `plugins/sqgame/` holds the unpacked
  cartridge, so Jesse's edits to the plugin need no install (Jesse's
  "Top-level plugins/").

## 2. Its commands

Commands only, under "sqgame" in Commands, none in the right drawer; Jesse
pins what he wants. Each is an Ex command (sqIDE turns `run.here` into
`:SqgameRunHere`).

Two are on sqIDE's Home as well, on its Run card beside Run debug and Run
release (2026-12-28, issue 6 of the sqIDE usability list: "Two Runs", the
play window hidden in Commands while Home's Run built the standalone app):
`run` as Play window and `stop` as Stop play. A command says so with
`"home": "<card>"` and `"label": "<button>"` in its declaration; one that
needs an argument (`run.here`) stays in Commands only.

| Command | Ex | Arguments | Does |
| --- | --- | --- | --- |
| `run` | `:SqgameRun` | | starts the open campaign from its start (test-play.md, section 5) |
| `run.here` | `:SqgameRunHere` | `place` (test-play.md, section 4) | starts it at a place |
| `stop` | `:SqgameStop` | | ends the game in the play window |
| `log` | `:SqgameLog` | | opens the last game's crash log, if it crashed |
| `validate` | `:SqgameValidate` | | loads the workspace's universe and campaign headless and lists every problem (the plan's game commands) |

- **The open campaign:** the campaign cartridge in the workspace (the
  folder holding a `campaign.*` manifest); with more than one, the one
  holding the file in the code editor, else the first by id, and the
  command says which (ours).
- **How `run` reaches the play window:** the tool writes the start file
  and answers with a new typed answer, `play` (ours; a squared task in
  `sq.tool` beside `text`, `open`, `edits`, `list` and `run`), which tells
  sqIDE to start its play window on that start file. A build that must
  come first is a `run` answer before it (test-play.md, section 5).

## 3. The game's commands

The debug console's commands (commands.md) appear in sqIDE too, from the
list the registry writes out (commands.md, section 6), under
"sqgame: game".

- **Names:** the console's name with `_` read as a word break, so
  `time_set` is `time.set` and `:SqgameTimeSet` (ours).
- **They run in the game, not in the tool:** each is declared with
  `"runs_in": "play"` (a new field, ours; a squared task), and sqIDE sends
  it over its own editor link ([editor-link.md](editor-link.md)) instead
  of starting the tool. The tool never opens the link itself, since the
  bridge takes one client and would take it from sqIDE.
- **When they show:** always listed (Jesse, 2026-12-24, "Always
  listed"), so a pin stays; run with no game, they say "no game is
  running; Run starts one". The plan's "while the game runs" is read as
  when they work, not when they are listed.

## 4. Its settings

Declared in the cartridge, drawn in its row in Settings, Plugins, kept
under `plugin.sqgame.` (ours for each):

| Setting | Type | Default | Means |
| --- | --- | --- | --- |
| `library` | choice: `workspace`, `pkg` | `workspace` | where Run takes the game's library when both exist |
| `build_first` | boolean | true | rebuild a workspace library whose sources are newer |
| `powers` | list | empty | test powers every Run turns on (test-play.md, section 6) |
| `link_port` | integer | 0 | the editor link's port; 0 picks a free one each Run |

## 5. Tests

- The cartridge imports with no problems from `sq.declare`, and its
  commands appear under "sqgame" in Commands with no program started at
  sqIDE's launch (plugin Sprint 1's rule).
- `sqgame describe` lists the same commands as the cartridge declares.
- `run` with no campaign in the workspace says so and starts nothing.
- A game command with no game running says so and sends nothing.
- Removing the plugin removes its commands, and files it made say which
  plugin made them (plugin Sprint 6).

## 6. Open questions for Jesse

1. Whether the game's commands show in Commands all the time or only while
   a game runs (section 3). The plan's Must says "while the game runs". Answered: always listed.

## 7. End goal and extension options

- **Needed:** the cartridge, its tool, its commands, the game's commands
  in sqIDE, Run and Run here.
- **Extension:** the tile map editor screen (Sprint 6, sqtile), universe
  and campaign trees and entity forms (Sprint 7), the sprite editor
  (Sprint 8), `pack` for a player install (the plan's Could).

## 8. Versions

Version 1. The cartridge's `version` follows the `sqgame` package's, and
`versions` names the program versions it was made for (sqIDE's
`PluginCommand::versions`).

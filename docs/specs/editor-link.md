# The editor link: sqIDE to the running game

Version 1. Status: accepted 2026-12-24 (Jesse, "Accept"), including the parts marked ours. Design note 19
("It is the editor's control channel to the running engine (Sprint 5)");
commands.md, sections 6 and 8. Parts marked "ours" are our proposals.
Research: [../research/sprint5-test-play.md](../research/sprint5-test-play.md).

How sqIDE talks to a game in the play window ([test-play.md](test-play.md)):
commands in, lines out, and whether the game is there.

## 0. Jesse's words

- The plan's Must: "A debug console reachable from sqIDE, with complete
  control over the running game (spawn, teleport, edit any entity, change
  time, reveal the map) ... Its commands appear in sqIDE's Commands
  search while the game runs."
- 2026-12-23: "A debug build includes the console."

## 1. It is squared's bridge

The debug build already carries squared's console bridge (`sq.console`'s
`Bridge`, squared `docs/programmer/console.md`): a TCP port on
127.0.0.1, a secret, every console line out, every line in run as a
command, files both ways. The editor link is that bridge, with no new
protocol (ours):

- **Port and secret per Run:** sqIDE picks a free port and makes a new
  secret of 32 letters and digits for each Run, and writes both in the
  start file (test-play.md, section 3); the game opens its bridge with
  them. A secret made per Run, read only from sqIDE's own files, keeps
  other apps out better than a build's fixed secret (ours).
- **One client:** the bridge takes one client, and a newer one takes
  over. sqIDE connects as soon as the game announces itself, so a
  `sqmake console` in sqterm started later takes the link from sqIDE, and
  sqIDE says "another console took the game's link" (ours).
- **What runs:** a line from sqIDE runs exactly as if typed in the
  game's console, on the model's thread at the next turn boundary
  (commands.md, section 3). Its output, and every other console line,
  comes back with its level (error, warning, info).

## 2. The game's state

| State | sqIDE sees | Status line (ours) |
| --- | --- | --- |
| starting | the play window started, the bridge not yet announced | "sqgame: starting" |
| running | connected, the secret accepted | "sqgame: running", with the game date |
| gone | the connection closed, or nothing after ten seconds of starting | "sqgame: stopped" and, if it crashed, "crash log" |

- **Game date:** sqIDE asks `time` once a second of real time while
  connected, and only while its status line shows (ours: one short line
  a second costs nothing on the model's thread).

## 3. Commands from sqIDE

- **A game command typed in sqIDE** (from Commands, `:` or a pin) goes
  to the game as one line; sqIDE shows the game's answer lines in its
  message area, errors in the error colour (ours).
- **Its end:** the bridge marks the end of each command's answer (its
  `set_busy` rule for long commands such as `dump`), so sqIDE knows when
  a command has finished and shows the next one's answer apart (ours).
- **Refused lines:** a command the game does not know, or with a bad
  argument, comes back as the console's own refusal
  (`spawn <id:species> [count:int]: "gobln" is not a species`).
- **No game running:** sqIDE does not send; it says "no game is running;
  Run starts one".

## 4. The command list sqIDE shows

- The registry writes its commands out as declarations for `sq.declare`
  (commands.md, section 6): each command's name, help line, arguments
  with their types, and the list's version.
- The game also answers a new command, `commands`, with that same list as
  JSON, so sqIDE can check that the running game offers what the plugin
  cartridge declared (ours). A command in one and not the other is shown
  with a note, never run blindly.
- **Argument completion** in sqIDE uses the same types: `id:<kind>`
  completes from the campaign's catalog, `cell` takes `here` and
  `there`, `being` takes `me` and `target` (commands.md, section 2).

## 5. Files

- `pull` brings a file from the game's folder to sqIDE's (a save, the
  crash log, a `dump`), as `sqconsole` does today.
- `push` is not used by Sprint 5: test play reads the workspace's
  cartridges straight from their folders (test-play.md, section 3).

## 6. Tests

- A link with the wrong secret is closed and the game keeps running.
- `spawn` sent from a test client shows the being in the game on the
  next turn, and its answer comes back with its end mark.
- `commands` lists the same commands as `help` and as the declarations.
- A second client takes over and the first is told.
- Ten thousand lines from the game in one second reach sqIDE or are
  counted as dropped (the bridge's rule); sqIDE never stalls.

## 7. End goal and extension options

- **Needed:** commands from sqIDE into the running game, its lines back,
  its state in the status line, the command list checked.
- **Extension:** inspector screens in sqIDE fed by `inspect` and `mind`
  (note 19), sending changed data for hot reload (the plan's Could), a
  link to a game on another device (only with a new trust design: the
  bridge stays on 127.0.0.1).

## 8. Versions

Version 1. The command list carries the version of commands.md; a list
sqIDE cannot read is shown as "this game is newer than the plugin".

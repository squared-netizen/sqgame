# Research: sqIDE runs the game (Sprint 5)

Read on 2026-12-24 for Sprint 5's specs. Where a source is given, I read
it that day. Lines marked **[general knowledge]** were not checked against
a source in this pass. Repositories were cloned shallowly from GitHub
(sqgame 7390105, sqIDE and squared at their default branches of
2026-12-24). Nothing was built or run.

## 0. Jesse's words

- 2026-12-16: "the plugin should add a tile map editor screen and some
  extra game specific commands to the code and gui editor. When the run
  command is used another screen the game screen should launch."
- 2026-12-17: "My vision is an EasyRPG style editor player setup. sqIDE
  with the sqgame plugin turns into the editor. while a dedicated player
  runs games on the engine." "the raw engine in the editor is a debug
  build and the player is optimized for speed."
- 2026-12-18 (question 7): the engine is its own program; the sqgame
  plugin adds the editor's screens and features to sqIDE and starts it.
  "what if the engine needs a change that requires a recompile? it needs
  an ide."
- 2026-12-18 (squared's extension plan, question 6): "When i open the
  tilemap editor a tool ahould start like sqgui when i open the gui
  editor. or neovim when i open the code editor. Follows the squared gui
  / model distinction."
- 2026-12-21: plugins add no right-drawer entries, "Commands only, I pin".
- 2026-12-23: "A debug build includes the console"; "A release build of
  the player strips out all the debug code."
- 2026-12-24: picked Sprint 5 to come next ("Sprint 5, sqIDE"), ahead of
  the agent Sprints 9 to 11.

**A wording to settle (ours, not his).** The plan's Sprint 5 line says
"the game screen opens as its own tab". That line is ours. His own words
say "another screen the game screen should launch" and that the engine is
"its own program". On Android a program with its own screen is its own
window, which sqIDE cannot show as one of its tabs; only something sqIDE
draws itself can be a tab. Section 4 sets out the choices.

## 1. What already exists

### In sqIDE

- **Plugins** (`sq_app/src/ide/plugins.cppm`): a plugin is a cartridge
  that names a program on PATH; its commands come from the cartridge's
  `consumers.squared.declares` (read at import, no program started at
  launch) or, if it declares none, from one `describe` kept beside it.
  Each command is an Ex command (`map.open` of sqgame becomes
  `:SqgameMapOpen`), listed in the Commands sheet under the plugin's
  title. A workspace's own plugins live in `plugins/<id>/`. A call gets
  `context` with the plugin's settings and its own data folder.
- **Typed answers** (squared `sq.tool`, `answer_of`): text, open a file,
  edits, a list, or a program to run. sqIDE already acts on each kind
  (`native_code.cpp`, around line 3860), so a plugin command can answer
  "run this" and sqIDE's Runner runs it.
- **The Runner** (`runner.cppm`): one long command at a time (a build, a
  run), its output watched without holding up the UI, stoppable.
- **Install and launch** (`docs/install-api.md`, `sq_android/api.cpp`):
  sqIDE's own API answers `status`, `launch`, `install` and `uninstall`;
  `install` uses Android's PackageInstaller, which asks the person each
  time; `launch` starts an app's launcher activity, with no extras.
- **Plugin libraries** (squared's `sq.plugin`, plugin Sprint 3): a
  compiled library loaded into sqIDE through versioned interfaces;
  `packages/sqplugin-hello` is the smallest one. Plugin Sprint 6
  (removal, health, safe start) was built on 2026-12-24.

### In squared

- **The bridge** (`sq.console`'s `Bridge`, `docs/programmer/console.md`):
  a `CONSOLE` build listens on 127.0.0.1 with a secret made by the build;
  every line the Console prints goes out, every line that comes in runs
  as a command, files go both ways (`push`, `pull`). `sqconsole` and
  `sqmake console` are its clients today, from a terminal (Jesse uses sqterm). Nothing off the
  phone can reach it.
- **Declarations** (`sq.declare`): how a cartridge says what it offers.

### In sqgame

- **The debug player** (player-app.md): the debug build of the player
  app has the console with every command; the release build has none.
- **The command registry** (commands.md, section 6): "The registry writes
  itself out as declarations for squared's `sq.declare` ... so sqIDE's
  Commands search lists exactly these while the game runs (Sprint 5,
  ours)." Its version 1 commands: `spawn`, `give`, `teleport`, `kill`,
  `heal`, `set`, `time_set`, `time_step`, `reveal`, `fov`, `inspect`,
  `mind`, `god`, plus `save`, `stats`, `time` and squared's built-ins.
- **The plan's Must:** "Run and Run here in sqIDE: start the debug engine
  on the current map and tile, the way RPG Maker's editor starts its
  player." "A debug console reachable from sqIDE ... Its commands appear
  in sqIDE's Commands search while the game runs."

## 2. How other editors start their game

### 2.1 RPG Maker and EasyRPG

From this repo's earlier research (editor-player.md, section 1.2):
EasyRPG Player takes RPG Maker's own arguments, `--test-play` (debug
scene: switches, variables, teleport; walk through walls with a key
held), `--battle-test N`, `--start-map-id N`, `--start-position X Y`,
`--start-party ...` and `--hide-title`. The editor's actions are Run game,
Run here (the current map and tile) and Battle test.

RPG Maker MZ's help (rpgmakerofficial.com, "Playtest") lists what only a
playtest has: F8 opens the developer tools, F9 opens the debug screen,
and Ctrl with an arrow key walks through obstacles.

What sqgame takes: the game is started with its start written down
(campaign, place, character, test mode); Run and Run here are the first
two actions; test-only powers are turned on by the start, not built into
the game for everyone.

### 2.2 Godot

Godot's docs ("Game embedding"): "The game always runs in a separate
process, no matter the embedding mode used. This means that if the game
crashes, it will not crash the editor." Three modes: embedded in the
editor's main window (a Game tab with a bar to pause, step a frame, set
the speed, and pick nodes in the running game to inspect), a floating
window, or disabled (its own window, as an exported game). Changes made
to the running game this way are lost when it stops.

Godot's Android editor ("Using the Android editor", and the editor's
`AndroidManifest.xml` on master): the game runs in activities of the
editor's own APK that each have their own process (`:GodotGame0`,
`:GodotGame1`, `:EmbeddedGodotGame`), so no APK is installed to play and a
crash takes only the play window. On small screens the play window can
run in picture-in-picture, where it "does not have input access".

What sqgame takes: the game in its own process is the industry's answer,
even when it looks embedded. On Android, a play window can be a second
process of the editor's own app rather than a second app.

### 2.3 Defold

Defold's manual ("Hot reloading resources"): Project, Build starts the
game; on a phone a debug build or Defold's development app is picked as
the target, the editor sends it all assets when it builds and runs, and
File, Hot Reload sends a changed resource to the running game (Lua is run
again, GUI, particles and shaders reload; `init()` is not run again).

What sqgame takes: data can go to a running game without a rebuild or an
install. That is the plan's Could ("Hot reload of changed data into the
running debug engine"), not Sprint 5.

## 3. The install prompt

Jesse's builds stop at Android's "Do you want to install this app?" each
time (his notes of 2026-12-23 and 2026-12-24). If Run installs a new
debug player for every engine change, sqIDE inherits that prompt.

Android has a way out for updates. The change that added silent updates
to AOSP (frameworks/base c17bbf82, its `SessionParams.setRequireUserAction`
Javadoc) lets an installer update an app with no prompt when all of these
hold: the installer has REQUEST_INSTALL_PACKAGES and declares
UPDATE_PACKAGES_WITHOUT_USER_ACTION, the session asks for no user action,
the app targets API 29 or later (rising with later Android versions), and
the installer is the installer of record of the installed version (or is
updating itself). The first install still asks once. The API arrived in
Android 12 (API 31) **[general knowledge: the level, from Android's API
diff list for 31; not checked against the reference page, which did not
load]**.

So: if sqterm and sqIDE ask for no user action on updates, an app they
installed once updates silently after that, the debug player included.
This is a squared and sqterm change, useful to every app built on the
phone, and it is not sqgame code (ours).

## 4. Where the game screen can live

| | A. The debug player app | B. A play window in sqIDE's app | C. A tab in sqIDE |
| --- | --- | --- | --- |
| What it is | The Sprint 4 player, debug build, its own Android app; sqIDE builds, installs and launches it and talks to it over the bridge | sqIDE's APK gets a play activity in its own process (Godot's Android way) that loads the game's debug engine as a plugin library | The engine's model runs headless as a child process; a sqgame view library loaded into sqIDE draws the bubble in a tab |
| "Its own program" | Yes | Yes, its own process | Yes for the model; the drawing runs in sqIDE |
| A sqIDE tab | No: its own window (switch apps or split screen) | No: its own window, picture-in-picture possible | Yes |
| Install per engine change | Yes (silent after the first, with section 3) | No | No |
| New work | Start options, the editor link, the plugin | All of A's, plus a second activity in squared's shim, the engine and its screens as a library, sqIDE's manifest | All of A's, plus the bubble snapshot across processes and the renderer and HUD as a library |
| Same build as players get | Yes, debug flags only | No: a library inside sqIDE | No |

**Decided 2026-12-24 (Jesse, "Play window in sqIDE"): B.** The game runs
in a play window of sqIDE's own app, in a process of its own, as Godot's
Android editor does; the specs follow [test-play.md](../specs/test-play.md).
The release player stays its own app. Our pick had been A:

Our pick: **A** for Sprint 5, with the silent updates of section 3 as a
squared task. It reuses the player and the bridge already built, it tests
the same program players run, and it meets the sprint's done-when. B or C
can come later without changing the specs below, because they only change
where the window is, not what Run sends or how commands reach the game.

## 5. Specs Sprint 5 needs (our proposal)

1. **Test play: Run and Run here.** What a start holds (universe and
   campaign cartridges, the place, the character, test powers such as
   walking through walls); how the debug player reads it; what Run does
   when the engine's code changed (rebuild and install) and when only
   data changed (push the cartridge, start again).
2. **The editor link.** How sqIDE reaches the running game: the bridge,
   its secret, one command line in and lines out, the game's state
   (starting, running, gone), and the list of commands it offers, with a
   version.
3. **The sqgame plugin cartridge.** Its id, the program it names, its
   commands (`run`, `run.here`, `stop`, and the game's own commands), its
   settings, and how it reaches sqIDE (pkg, and `plugins/sqgame/` in a
   workspace).

## 6. Questions this leaves for Jesse

1. Where the game screen lives (section 4). Answered: B, the play window.
2. How Run here picks its place before the tile map editor exists
   (Sprint 6): a place typed in the command, the cursor's cell in a map
   file, or a named place from the campaign. Answered 2026-12-24: a site
   and a cell typed in the command ("Site and cell in the command").
3. Whether the game's commands show in Commands all the time or only
   while a game runs. Answered 2026-12-24: "Always listed".
4. Which test powers a test-play start gets (RPG Maker's walk through
   walls, CDDA's debug menu, `god`). Answered 2026-12-24: "Yes,
   three start powers" (god, reveal, walk through walls).
5. Whether Sprint 5 moving ahead of 9 to 11 moves the other editor
   sprints (6 to 8) ahead too, or only Sprint 5. Answered 2026-12-24: "Only
   Sprint 5 moves".

## Sources

- Godot docs, "Game embedding": https://docs.godotengine.org/en/stable/tutorials/editor/game_embedding.html
- Godot docs, "Using the Android editor": https://docs.godotengine.org/en/stable/tutorials/editor/using_the_android_editor.html
- Godot editor `AndroidManifest.xml` (master): https://github.com/godotengine/godot/blob/master/platform/android/java/editor/src/main/AndroidManifest.xml
- Defold manual, "Hot reloading resources": https://defold.com/manuals/hot-reload
- RPG Maker MZ help, playtest: https://rpgmakerofficial.com/product/MZ_help-en/01_06.html
- AOSP, silent updates: https://android.googlesource.com/platform/frameworks/base/+/c17bbf82ce4b%5E%21/
- Android `PackageInstaller.SessionParams`: https://developer.android.com/reference/android/content/pm/PackageInstaller.SessionParams
- This repo: docs/research/editor-player.md, docs/specs/commands.md, docs/specs/player-app.md
- sqIDE: sq_app/src/ide/plugins.cppm, runner.cppm, docs/install-api.md
- squared: docs/plans/extensions.md, docs/programmer/console.md, tool.md, plugin.md

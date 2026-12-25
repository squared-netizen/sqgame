# Sprint 5 build: gap decisions

Decisions made while building Sprint 5 (sqIDE runs the game) from its
accepted specs (test-play.md, editor-link.md, sqgame-plugin.md), where a
spec left a choice open or the code showed a better way. Numbered on from
Sprint 4's (sprint4-decisions.md ends at 63). Each is ours unless a quote
says otherwise; any of them changes on Jesse's word.

64. **The game library is the player's own objects, linked again.** squared's
    Android template gains `app.play`: the debug build links its objects a
    second time as a plugin library (`libsqgame-play.so`), so nothing is
    compiled twice (sqmake refuses one object made by two rules). The game
    tells a test play start from an app start by which of its entries
    Android's activity reaches, not by a compile flag.
65. **`runs_in` needs no squared change.** sq.declare keeps fields it does not
    know, so the game's commands carry `"runs_in": "play"` and sqIDE reads it.
66. **sqIDE writes the start file.** The tool's `play` answer carries the start
    file's contents; sqIDE writes `play/start.json` itself and fills in
    `bridge`, since the port and the secret are sqIDE's to make (the spec had
    the tool write the file).
67. **Stop and Log are the tool's commands too**, answering `play` with
    `stop` or `log`, so every sqgame command comes from the plugin.
68. **The game's own names.** `sqgame.play` was already the engine's turn
    module, so the library's module is `sqgame.player.play_window` and its
    make `sqgame::player::play_window::make`.
69. **The test play's files are `files/play/`** in sqIDE's app: the start
    file, the game's saves (if `save` is typed), its log and its crash log,
    so nothing of the game mixes with sqIDE's own files.
70. **Run here needs a site with a player character.** A site is built with
    its own player character; Run here on a site that defines none says so.
    The test campaign has one site.
71. **Only the campaign's own player character, for now.** `character` other
    than the campaign's is refused by name until playing another being comes
    (Sprint 9's successor, decisions "Only as successor or with powers").
72. **`reveal` with no radius is the site.** The `reveal` power runs `reveal`
    with no radius, which now reveals every storey of the site the game began
    in; with a radius it is as before.
73. **walk_through still stops at beings** and at a vessel's hull (a vessel's
    own grid keeps its crossing rules); only walls and closed doors give way.
74. **The workspace's library is `player/build/debug/libsqgame-play.so`**,
    where the player's debug build puts it, built by
    `sqmake -C player --debug build/debug/libsqgame-play.so` (the spec named
    `build/debug/lib/`).
75. **The title shows while the game loads.** Test play starts with the
    title screen under a game that starts at once, so a start file the game
    refuses shows why there instead of a blank window; once the game is up,
    the title never shows, and the game ending ends the window.
76. **A command's end mark waits for the model's answer**, at most ten
    seconds, so sqIDE shows each command's answer apart (editor-link.md,
    section 3); a command typed with no game running is answered "no game is
    running".
77. **Cartridges are packed before each Run.** The engine reads cartridges
    packed only (Jesse, 2026-12-22: "sqcart 3.0 cartridge are designed to be
    used packaged"), so the spec's "cartridges as folders" is read as the
    workspace's folders packed into the play folder by the sqgame tool before
    each Run (sqdrive's pack, quick for a campaign); the start file names
    packed files.
78. **The cartridge is `plugins/plugin.sqgame/`**, the workspace's own
    plugins folder (Jesse, "Top-level plugins/"), so sqIDE reads it straight
    from sqgame's repository; `plugin/` holds the program's sources. Its
    manifest is written by the program (`sqmake plugin`), from the debug
    registry's commands, and a test fails when the committed one is stale.
79. **The powers setting is three switches** (god, reveal, walk through
    walls): squared's Settings draws no list.
80. **Run here takes four arguments**, a site and then x, y and storey, each
    its own word, since sqIDE reads a command's words by type.
81. **The packed cartridges go in the plugin's own folder** (the `data` a call
    names), or `build/plugin/` of the workspace for a workspace's own plugin,
    which has no folder of its own.
82. **Until pkg has an sqgame package, `sqmake install-tool`** puts the
    program on PATH ($PREFIX/bin) from the workspace, the way sqIDE finds a
    plugin's program.
83. **The play window reads the game's assets from the debug build's
    staged folder** (`player/build/debug-assets`), named in the start file
    as `assets`: the play process's APK is sqIDE's, so Internal from the
    asset manager found sqIDE's assets, not the game's (no dev art, no
    console font). squared's `AndroidStorageRoots::assets_root` (squared PR
    296) serves Internal from that folder. Run builds first when the dev
    art, the app's assets or the console fonts are newer than what is
    staged, since the build is what stages them.
84. **Run works with the player opened as its own workspace.** Jesse opens
    `player` (sqgame's player program) as the workspace, and the nested
    workspaces plan in sqIDE makes it one. The plugin looks for the nearest
    folder at or above the open workspace that holds `player/build.lua` and
    `cartridge/tree`, and runs that repository's game; the shown file is
    taken relative to it, so "the campaign holding the file shown" still
    holds.

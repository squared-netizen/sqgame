# The sqgame player

The program that runs a universe and a campaign on the phone: title, new
game, play, save, load ([../docs/specs/player-app.md](../docs/specs/player-app.md)).
A workspace of squared's Android template (`template.android.cpp` 0.11.0),
held by sqgame's workspace (its `SQ-INF/manifest.json` lists `player` under
`holds`, so `square find` and sqIDE's Workspaces show it under sqgame),
built with sqmake; the engine comes from this repository
(`../cartridge/tree`, through `sq/build/package_sqgame.lua`). Which
squared: `$SQUARED`, else squared's repository cloned beside sqgame
(`~/squared` with `~/sqgame`; the build says "squared from ..."), else the
SDK's. The game tests squared's widgets, so a change made in squared for it
reaches the phone from the clone (`git pull` there) before an SDK release.

## Build and install

In Termux, in this folder:

```sh
sqmake dev-tiles         # once: fetch and make the CDDA dev tiles (CC
                         # BY-SA, never committed; needs git and lua5.4)
sqmake --debug install   # the debug build on the phone: the Console with
                         # sqgame's commands (three fingers open it), the
                         # dev tiles if made (glyphs if not), debuggable
sqmake cartridges        # the test universe and campaign, packed and
                         # pushed into the debug build (starts the app)
sqmake                   # the release build: -O3, no console, no debug
                         # code, no dev art
sqmake check-release     # after `sqmake`: no debug command in its symbols
sqmake console           # a debug build's Console here in Termux
```

Each build packs its own copy of `sq_app/assets`: `build/debug-assets`
adds the dev art (CC BY-SA, never shipped) and `build/release-assets`
never has it, so a release APK has no dev folder. A `sq_app/assets/dev/`
left by an older build is never packed; it can be removed
(`rm -r sq_app/assets/dev`).

## Playing the test game

1. With the debug build installed, `sqmake cartridges`: it packs them,
   starts the app and pushes them into its files through the Console.
   (The app can't read another app's files in Download without a storage
   permission, so copying them there doesn't work yet.)
2. In the app: **Cartridges**, **Import...**; the picker opens on **App**,
   where they are. Pick each `.sq` (the universe first). They are copied
   into the app's library.
3. **New game**, tap *First Landing*: the test compound outside the
   frontier fort.
4. The pad (bottom left) walks; its centre waits a turn, held it rests.
   The three keys (bottom right) tap or swipe in eight directions; hold
   one to see its nine actions. Tap a cell to look at it, tap it again to
   walk there. Back opens the pause menu: Save, Settings, Quit to title.
5. **Continue** on the title loads the newest save.

## Where things are

| File | Holds |
| --- | --- |
| `sq_app/src/main.cpp` | `squared_main`, and the Console's commands in a debug build |
| `sq_app/src/library.cppm` | the cartridges and saves in the app's storage: import, export, slots |
| `sq_app/src/model.cppm` | the game on the model thread: telegrams in, snapshots out |
| `sq_app/src/ui.cppm` | the screens, the play view (map and HUD), Settings |
| `sq_android/play.cpp` | what a run in sqIDE's play window needs of Android; the rest is squared's platform layer |
| `../test/player_test.cpp` | the app driven on the desktop, as a finger would |

The decisions made while building it are in
[../docs/plans/sprint4-decisions.md](../docs/plans/sprint4-decisions.md).
`sq/build/template.lua` says every setting of `build.lua`; `docs/app.md` is
the template's own guide.
